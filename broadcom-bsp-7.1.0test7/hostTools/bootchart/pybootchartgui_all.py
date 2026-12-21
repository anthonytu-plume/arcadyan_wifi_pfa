#!/usr/bin/env python3
"""
Detailed Bootchart Visualization - Shows per-process timing
"""

import sys
import os
import tarfile
import tempfile
import shutil
import re
from collections import defaultdict

try:
    import cairo
    HAS_CAIRO = True
except ImportError:
    HAS_CAIRO = False
    print("Warning: pycairo not installed. Install with: pip install pycairo")

def parse_proc_ps(data):
    """Parse proc_ps.log and extract process timing with active periods.
    
    Tracks when each process appears and disappears from the log.
    Returns processes with list of active periods (start, end) tuples.
    Also extracts parent process info for better identification.
    """
    processes = {}
    current_time = 0
    prev_time = None
    all_timestamps = []
    
    # First pass: collect all timestamps and process appearances per timestamp
    timestamp_processes = {}  # timestamp -> set of pids present
    
    for line in data.split('\n'):
        line = line.strip()
        if not line:
            continue
        if re.match(r'^\d+$', line):
            current_time = int(line)
            all_timestamps.append(current_time)
            if current_time not in timestamp_processes:
                timestamp_processes[current_time] = set()
            continue
        
        # Parse: PID (name) state PPID ...
        match = re.match(r'^(\d+)\s+\(([^)]+)\)\s+\S+\s+(\d+)', line)
        if match:
            pid = int(match.group(1))
            name = match.group(2)
            ppid = int(match.group(3))
            
            if current_time in timestamp_processes:
                timestamp_processes[current_time].add(pid)
            
            if pid not in processes:
                processes[pid] = {
                    'name': name,
                    'ppid': ppid,
                    'first_seen': current_time,
                    'last_seen': current_time,
                    'appearances': set(),  # set of timestamps when process was seen
                }
            processes[pid]['last_seen'] = current_time
            processes[pid]['appearances'].add(current_time)
    
    # Sort timestamps
    all_timestamps = sorted(set(all_timestamps))
    
    # Second pass: calculate active periods for each process
    for pid, info in processes.items():
        appearances = sorted(info['appearances'])
        periods = []
        
        if appearances:
            period_start = appearances[0]
            prev_ts = appearances[0]
            
            for ts in appearances[1:]:
                # Find the index of prev_ts and ts in all_timestamps
                prev_idx = all_timestamps.index(prev_ts)
                curr_idx = all_timestamps.index(ts)
                
                # If there's a gap (process was missing in intermediate samples), end the period
                if curr_idx - prev_idx > 1:
                    # Process was not seen in the intermediate sample(s)
                    periods.append((period_start, prev_ts))
                    period_start = ts
                
                prev_ts = ts
            
            # Close the last period
            periods.append((period_start, prev_ts))
        
        info['periods'] = periods
        # Remove the appearances set to save memory
        del info['appearances']
    
    # Post-process: enhance names for generic commands (insmod, modprobe, etc.)
    # by adding parent process info
    generic_commands = {'insmod', 'modprobe', 'rmmod', 'sh', 'bash', 'ash', 'sleep', 'usleep', 'cat', 'echo', 'grep', 'awk', 'sed', 'cut', 'head', 'tail', 'wc', 'sort', 'nft'}
    
    for pid, info in processes.items():
        if info['name'] in generic_commands:
            ppid = info.get('ppid', 0)
            if ppid > 1 and ppid in processes:
                parent_name = processes[ppid]['name']
                # Truncate parent name if too long
                if len(parent_name) > 15:
                    parent_name = parent_name[:15]
                info['display_name'] = f"{info['name']} ({parent_name})"
            else:
                info['display_name'] = info['name']
        else:
            info['display_name'] = info['name']
    
    return processes, all_timestamps

def parse_proc_stat(data):
    """Parse proc_stat.log and extract CPU usage over time"""
    cpu_data = []
    current_time = 0
    prev_values = None
    
    for line in data.split('\n'):
        line = line.strip()
        if not line:
            continue
        if re.match(r'^\d+$', line):
            current_time = int(line)
            continue
        
        if line.startswith('cpu '):
            parts = line.split()
            if len(parts) >= 5:
                user = int(parts[1])
                nice = int(parts[2])
                system = int(parts[3])
                idle = int(parts[4])
                iowait = int(parts[5]) if len(parts) > 5 else 0
                
                total = user + nice + system + idle + iowait
                
                if prev_values is not None:
                    d_user = user - prev_values['user']
                    d_nice = nice - prev_values['nice']
                    d_system = system - prev_values['system']
                    d_idle = idle - prev_values['idle']
                    d_iowait = iowait - prev_values['iowait']
                    d_total = d_user + d_nice + d_system + d_idle + d_iowait
                    
                    if d_total > 0:
                        cpu_pct = 100.0 * (d_user + d_nice + d_system) / d_total
                        io_pct = 100.0 * d_iowait / d_total
                        cpu_data.append({
                            'time': current_time / 100.0,
                            'cpu': min(cpu_pct, 100),
                            'iowait': min(io_pct, 100),
                            'user': 100.0 * d_user / d_total,
                            'system': 100.0 * d_system / d_total,
                        })
                
                prev_values = {
                    'user': user, 'nice': nice, 'system': system,
                    'idle': idle, 'iowait': iowait, 'time': current_time
                }
    
    return cpu_data

def parse_proc_diskstats(data):
    """Parse proc_diskstats.log and extract disk I/O over time"""
    io_data = []
    current_time = 0
    prev_values = {}
    
    for line in data.split('\n'):
        line = line.strip()
        if not line:
            continue
        if re.match(r'^\d+$', line):
            if prev_values:
                total_read = sum(v.get('d_read', 0) for v in prev_values.values())
                total_write = sum(v.get('d_write', 0) for v in prev_values.values())
                if total_read > 0 or total_write > 0:
                    io_data.append({
                        'time': current_time / 100.0,
                        'read': total_read,
                        'write': total_write,
                    })
            current_time = int(line)
            continue
        
        parts = line.split()
        if len(parts) >= 14:
            dev_name = parts[2]
            if dev_name.startswith('loop') or dev_name.startswith('ram') or dev_name.startswith('zram'):
                continue
            
            reads = int(parts[5])
            writes = int(parts[9])
            
            if dev_name in prev_values:
                prev = prev_values[dev_name]
                prev_values[dev_name] = {
                    'reads': reads,
                    'writes': writes,
                    'd_read': reads - prev['reads'],
                    'd_write': writes - prev['writes'],
                }
            else:
                prev_values[dev_name] = {
                    'reads': reads,
                    'writes': writes,
                    'd_read': 0,
                    'd_write': 0,
                }
    
    return io_data

def load_bootchart(path):
    """Load bootchart data from tarball"""
    if os.path.isfile(path) and (path.endswith('.tgz') or path.endswith('.tar.gz')):
        tmpdir = tempfile.mkdtemp()
        try:
            with tarfile.open(path, 'r:gz') as tar:
                tar.extractall(tmpdir)
            
            proc_ps_path = os.path.join(tmpdir, 'proc_ps.log')
            proc_stat_path = os.path.join(tmpdir, 'proc_stat.log')
            proc_diskstats_path = os.path.join(tmpdir, 'proc_diskstats.log')
            header_path = os.path.join(tmpdir, 'header')
            
            processes = {}
            header = {}
            cpu_data = []
            io_data = []
            all_timestamps = []
            
            if os.path.exists(proc_ps_path):
                with open(proc_ps_path, 'r') as f:
                    processes, all_timestamps = parse_proc_ps(f.read())
            
            if os.path.exists(proc_stat_path):
                with open(proc_stat_path, 'r') as f:
                    cpu_data = parse_proc_stat(f.read())
            
            if os.path.exists(proc_diskstats_path):
                with open(proc_diskstats_path, 'r') as f:
                    io_data = parse_proc_diskstats(f.read())
            
            if os.path.exists(header_path):
                with open(header_path, 'r') as f:
                    for line in f:
                        if '=' in line:
                            key, _, value = line.partition('=')
                            header[key.strip()] = value.strip()
            
            return processes, header, cpu_data, io_data
        finally:
            shutil.rmtree(tmpdir)
    else:
        raise ValueError(f"Invalid bootchart path: {path}")

def render_detailed_chart(processes, header, output_file, output_format='svg'):
    """Render detailed bootchart with per-process timing"""
    if not HAS_CAIRO:
        print("Error: pycairo is required for rendering")
        return False
    
    # Filter and prepare process data
    process_list = []
    min_time = float('inf')
    max_time = 0
    
    for pid, info in processes.items():
        start = info['first_seen'] / 100.0
        end = info['last_seen'] / 100.0
        duration = end - start
        name = info['name']
        
        # Include all processes/threads
        process_list.append({
            'pid': pid,
            'name': name,
            'start': start,
            'end': end,
            'duration': duration
        })
        min_time = min(min_time, start)
        max_time = max(max_time, end)
    
    # Sort by start time
    process_list.sort(key=lambda x: x['start'])
    
    # No limit - show all processes/threads
    
    # Calculate dimensions
    margin_left = 200
    margin_right = 50
    margin_top = 100
    margin_bottom = 50
    row_height = 18
    
    width = 1400
    height = margin_top + len(process_list) * row_height + margin_bottom
    chart_width = width - margin_left - margin_right
    
    duration = max_time - min_time
    if duration <= 0:
        duration = 1
    
    # Create surface
    if output_format == 'svg':
        surface = cairo.SVGSurface(output_file, width, height)
    elif output_format == 'pdf':
        surface = cairo.PDFSurface(output_file, width, height)
    else:
        surface = cairo.ImageSurface(cairo.FORMAT_ARGB32, int(width), int(height))
    
    ctx = cairo.Context(surface)
    
    # White background
    ctx.set_source_rgb(1, 1, 1)
    ctx.rectangle(0, 0, width, height)
    ctx.fill()
    
    # Title
    ctx.set_source_rgb(0, 0, 0)
    ctx.select_font_face("Sans", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
    ctx.set_font_size(16)
    title = header.get('title', 'Boot Chart')
    ctx.move_to(20, 30)
    ctx.show_text(f"Boot Chart - Process Timeline")
    
    ctx.set_font_size(11)
    ctx.move_to(20, 50)
    ctx.show_text(f"System: {header.get('system.uname', 'N/A')}")
    ctx.move_to(20, 65)
    ctx.show_text(f"Total boot time: {duration:.2f} seconds | Processes shown: {len(process_list)}")
    
    # Time axis
    ctx.set_font_size(9)
    ctx.set_source_rgb(0.5, 0.5, 0.5)
    
    # Draw time markers every second
    for t in range(int(min_time), int(max_time) + 2):
        x = margin_left + ((t - min_time) / duration) * chart_width
        if x < margin_left or x > width - margin_right:
            continue
        
        # Vertical grid line
        ctx.set_source_rgba(0.8, 0.8, 0.8, 0.5)
        ctx.move_to(x, margin_top)
        ctx.line_to(x, height - margin_bottom)
        ctx.stroke()
        
        # Time label
        ctx.set_source_rgb(0.3, 0.3, 0.3)
        ctx.move_to(x - 10, margin_top - 5)
        ctx.show_text(f"{t}s")
    
    # Color palette
    colors = [
        (0.2, 0.4, 0.8),   # Blue
        (0.8, 0.3, 0.2),   # Red
        (0.2, 0.7, 0.3),   # Green
        (0.9, 0.6, 0.1),   # Orange
        (0.6, 0.2, 0.8),   # Purple
        (0.1, 0.7, 0.7),   # Cyan
        (0.8, 0.4, 0.6),   # Pink
        (0.5, 0.5, 0.2),   # Olive
    ]
    
    # Draw process bars
    ctx.set_font_size(8)
    
    for i, p in enumerate(process_list):
        y = margin_top + i * row_height
        
        # Calculate bar position
        bar_start = margin_left + ((p['start'] - min_time) / duration) * chart_width
        bar_width = max((p['duration'] / duration) * chart_width, 3)
        bar_end = bar_start + bar_width
        
        # Draw bar
        color = colors[i % len(colors)]
        ctx.set_source_rgba(color[0], color[1], color[2], 0.8)
        ctx.rectangle(bar_start, y + 2, bar_width, row_height - 4)
        ctx.fill()
        
        # Draw border
        ctx.set_source_rgba(color[0] * 0.7, color[1] * 0.7, color[2] * 0.7, 1)
        ctx.rectangle(bar_start, y + 2, bar_width, row_height - 4)
        ctx.stroke()
        
        # Process name on left
        ctx.set_source_rgb(0, 0, 0)
        label = f"{p['name'][:25]}"
        ctx.move_to(10, y + row_height - 5)
        ctx.show_text(label)
        
        # Duration label - show for all processes
        if p['duration'] >= 0.1:
            dur_text = f"{p['duration']:.1f}s"
        elif p['duration'] > 0:
            dur_text = f"{p['duration']*1000:.0f}ms"
        else:
            dur_text = "<0.2s"  # Less than one sample period
        
        text_extents = ctx.text_extents(dur_text)
        
        if bar_width > text_extents.width + 10:
            # Text inside bar
            ctx.set_source_rgb(1, 1, 1)
            ctx.move_to(bar_start + 3, y + row_height - 5)
        else:
            # Text after bar
            ctx.set_source_rgb(0, 0, 0)
            ctx.move_to(bar_end + 3, y + row_height - 5)
        ctx.show_text(dur_text)
        
        # PID label
        ctx.set_source_rgb(0.5, 0.5, 0.5)
        ctx.move_to(margin_left - 45, y + row_height - 5)
        ctx.show_text(f"({p['pid']})")
    
    # Legend
    ctx.set_source_rgb(0, 0, 0)
    ctx.set_font_size(10)
    ctx.move_to(20, height - 20)
    ctx.show_text(f"Time range: {min_time:.2f}s to {max_time:.2f}s")
    
    if output_format == 'png':
        surface.write_to_png(output_file)
    
    surface.finish()
    return True

def render_html_chart(processes, header, output_file, cpu_data=None, io_data=None):
    """Render interactive HTML bootchart with search functionality"""
    if cpu_data is None:
        cpu_data = []
    if io_data is None:
        io_data = []
    
    process_list = []
    min_time = float('inf')
    max_time = 0
    
    for pid, info in processes.items():
        start = info['first_seen'] / 100.0
        end = info['last_seen'] / 100.0
        name = info['name']
        display_name = info.get('display_name', name)
        
        # Convert periods from timestamps to seconds
        periods = [(p[0] / 100.0, p[1] / 100.0) for p in info.get('periods', [(info['first_seen'], info['last_seen'])])]
        
        # Calculate total active duration (sum of all periods)
        total_duration = sum(p[1] - p[0] for p in periods)
        
        process_list.append({
            'pid': pid,
            'ppid': info.get('ppid', ''),
            'name': name,
            'display_name': display_name,
            'start': start,
            'end': end,
            'duration': total_duration,
            'periods': periods,  # List of (start, end) tuples
        })
        min_time = min(min_time, start)
        max_time = max(max_time, end)
    
    process_list.sort(key=lambda x: x['start'])
    total_duration = max_time - min_time
    
    html = f'''<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Boot Chart - Process Timeline</title>
    <style>
        * {{ box-sizing: border-box; }}
        body {{ 
            font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
            margin: 0; padding: 20px; background: #f5f5f5;
        }}
        .header {{ 
            background: white; padding: 20px; border-radius: 8px; 
            margin-bottom: 20px; box-shadow: 0 2px 4px rgba(0,0,0,0.1);
        }}
        .header h1 {{ margin: 0 0 10px 0; color: #333; }}
        .header .info {{ color: #666; font-size: 14px; }}
        .controls {{
            background: white; padding: 15px; border-radius: 8px;
            margin-bottom: 20px; box-shadow: 0 2px 4px rgba(0,0,0,0.1);
            display: flex; gap: 15px; flex-wrap: wrap; align-items: center;
        }}
        .controls input[type="text"] {{
            padding: 8px 12px; border: 1px solid #ddd; border-radius: 4px;
            font-size: 14px; width: 350px;
        }}
        .search-help {{
            font-size: 11px; color: #888; margin-top: 5px;
        }}
        .search-container {{
            display: flex; flex-direction: column;
        }}
        .controls select {{
            padding: 8px 12px; border: 1px solid #ddd; border-radius: 4px;
            font-size: 14px;
        }}
        .controls button {{
            padding: 8px 16px; background: #4a90d9; color: white;
            border: none; border-radius: 4px; cursor: pointer; font-size: 14px;
        }}
        .controls button:hover {{ background: #357abd; }}
        .controls .stats {{ margin-left: auto; color: #666; font-size: 14px; }}
        .chart-container {{
            background: white; border-radius: 8px; padding: 20px;
            box-shadow: 0 2px 4px rgba(0,0,0,0.1); overflow-x: auto;
        }}
        .time-axis {{
            display: flex; margin-left: 220px; margin-bottom: 5px;
            border-bottom: 1px solid #ddd; padding-bottom: 5px;
            position: sticky; top: 0; background: white; z-index: 10;
        }}
        .time-marker {{
            position: absolute; font-size: 11px; color: #666;
            transform: translateX(-50%);
        }}
        .process-row {{
            display: flex; align-items: center; height: 24px;
            border-bottom: 1px solid #f0f0f0; transition: background 0.2s;
        }}
        .process-row:hover {{ background: #f8f8f8; }}
        .process-row.highlight {{ background: #fff3cd; }}
        .process-row.hidden {{ display: none; }}
        .process-name {{
            width: 150px; font-size: 12px; padding-right: 10px;
            white-space: nowrap; overflow: hidden; text-overflow: ellipsis;
            flex-shrink: 0;
        }}
        .process-pid, .process-ppid {{
            width: 60px; font-size: 11px; color: #888; flex-shrink: 0;
            text-align: right; padding-right: 10px;
        }}
        .process-bar-container {{
            flex: 1; height: 16px; position: relative;
            min-width: 800px;
        }}
        .process-bar {{
            position: absolute; height: 14px; top: 1px;
            border-radius: 2px; min-width: 3px;
            display: flex; align-items: center; padding-left: 4px;
            font-size: 10px; color: white; white-space: nowrap;
            overflow: hidden; cursor: pointer;
            z-index: 1;
        }}
        .process-bar:hover {{ filter: brightness(1.1); z-index: 100; }}
        .duration-label {{
            font-size: 11px; color: #666; margin-left: 5px;
            position: absolute; white-space: nowrap;
        }}
        .tooltip {{
            position: fixed; background: #333; color: white;
            padding: 8px 12px; border-radius: 4px; font-size: 12px;
            pointer-events: none; z-index: 10000; display: none;
            max-width: 300px; box-shadow: 0 2px 8px rgba(0,0,0,0.3);
        }}
        .process-row {{ position: relative; }}
        .graphs-container {{
            background: white; border-radius: 8px; padding: 20px;
            margin-bottom: 20px; box-shadow: 0 2px 4px rgba(0,0,0,0.1);
        }}
        .graph-title {{
            font-size: 14px; font-weight: bold; margin-bottom: 10px; color: #333;
        }}
        .graph-row {{
            display: flex; gap: 20px; margin-bottom: 20px;
        }}
        .graph-box {{
            flex: 1; min-width: 0;
        }}
        .graph-canvas {{
            width: 100%; height: 120px; border: 1px solid #e0e0e0; border-radius: 4px;
            background: #fafafa;
        }}
        .graph-legend {{
            display: flex; gap: 15px; font-size: 11px; margin-top: 5px; color: #666;
        }}
        .legend-item {{
            display: flex; align-items: center; gap: 4px;
        }}
        .legend-color {{
            width: 12px; height: 12px; border-radius: 2px;
        }}
        .grid-line {{
            position: absolute; top: 0; bottom: 0; width: 1px;
            background: #e0e0e0; pointer-events: none;
        }}
    </style>
</head>
<body>
    <div class="header">
        <h1>Boot Chart - Process Timeline</h1>
        <div class="info">
            <div>System: {header.get('system.uname', 'N/A')}</div>
            <div>Logging started at: {min_time:.2f}s | Logging ended at: {max_time:.2f}s | Logged duration: {total_duration:.2f}s</div>
            <div>Total processes: {len(process_list)} | CPU samples: {len(cpu_data)} | I/O samples: {len(io_data)}</div>
            <div style="color: #e67e22; margin-top: 5px; font-size: 12px;">
                <strong>Note:</strong> Bootchart logging started at {min_time:.2f}s after kernel boot. 
                Processes shown with start time {min_time:.2f}s (e.g., init, kthreadd) were already running when logging began.
            </div>
        </div>
    </div>
    
    <div class="controls">
        <div class="search-container">
            <input type="text" id="search" placeholder="wl | hostapd | bcm  OR  wl + mngr  (use | for OR, + for AND)">
            <span class="search-help">Use <b>|</b> for OR, <b>+</b> for AND, <b>!</b> to exclude. Example: <code>wl | hostapd</code> or <code>wl + mngr</code> or <code>bcm + !msgd</code></span>
        </div>
        <select id="sortBy">
            <option value="start">Sort by Start Time</option>
            <option value="duration">Sort by Duration</option>
            <option value="name">Sort by Name</option>
            <option value="pid">Sort by PID</option>
        </select>
        <select id="filterDuration">
            <option value="0">All Durations</option>
            <option value="0.1">Duration >= 0.1s</option>
            <option value="0.5">Duration >= 0.5s</option>
            <option value="1">Duration >= 1s</option>
            <option value="5">Duration >= 5s</option>
        </select>
        <button onclick="resetFilters()">Reset</button>
        <button onclick="exportVisible()">Export Visible</button>
        <span class="stats">Showing: <span id="visibleCount">{len(process_list)}</span> / {len(process_list)}</span>
    </div>
    
    <div class="graphs-container">
        <div class="graph-row">
            <div class="graph-box">
                <div class="graph-title">CPU Usage</div>
                <canvas id="cpuCanvas" class="graph-canvas"></canvas>
                <div class="graph-legend">
                    <span class="legend-item"><span class="legend-color" style="background: #3366cc;"></span> User</span>
                    <span class="legend-item"><span class="legend-color" style="background: #dc3912;"></span> System</span>
                    <span class="legend-item"><span class="legend-color" style="background: #ff9900;"></span> I/O Wait</span>
                </div>
            </div>
            <div class="graph-box">
                <div class="graph-title">Disk I/O (sectors)</div>
                <canvas id="ioCanvas" class="graph-canvas"></canvas>
                <div class="graph-legend">
                    <span class="legend-item"><span class="legend-color" style="background: #109618;"></span> Read</span>
                    <span class="legend-item"><span class="legend-color" style="background: #990099;"></span> Write</span>
                </div>
            </div>
        </div>
    </div>
    
    <div class="chart-container">
        <div class="time-axis" id="timeAxis" style="position: relative; height: 25px;">
'''
    
    # Add time markers
    for t in range(int(min_time), int(max_time) + 2):
        if t >= min_time and t <= max_time:
            pos = ((t - min_time) / total_duration) * 100
            html += f'            <span class="time-marker" style="left: calc(220px + {pos}%)">{t}s</span>\n'
    
    html += '        </div>\n        <div id="processRows">\n'
    
    colors = [
        '#3366cc', '#dc3912', '#109618', '#ff9900',
        '#990099', '#0099c6', '#dd4477', '#66aa00',
    ]
    
    # Add process rows
    for i, p in enumerate(process_list):
        color = colors[i % len(colors)]
        periods = p.get('periods', [(p['start'], p['end'])])
        num_periods = len(periods)
        
        if p['duration'] >= 0.1:
            dur_text = f"{p['duration']:.1f}s"
        elif p['duration'] > 0:
            dur_text = f"{p['duration']*1000:.0f}ms"
        else:
            dur_text = "<10ms"
        
        # Add periods count if more than 1
        periods_info = f" ({num_periods} segments)" if num_periods > 1 else ""
        
        # Generate bars for each active period
        bars_html = ""
        for idx, (period_start, period_end) in enumerate(periods):
            period_duration = period_end - period_start
            bar_left = ((period_start - min_time) / total_duration) * 100
            bar_width = max((period_duration / total_duration) * 100, 0.2)
            
            # Only show duration text on the last (or only) bar
            show_text = (idx == len(periods) - 1) and bar_width > 3
            bar_text = dur_text if show_text else ''
            
            bars_html += f'''                    <div class="process-bar" style="left: {bar_left}%; width: {bar_width}%; background: {color};">{bar_text}</div>
'''
        
        # Position duration label after the last period
        last_period_end = periods[-1][1] if periods else p['end']
        label_left = ((last_period_end - min_time) / total_duration) * 100
        
        # Prepare periods data as JSON for tooltip
        periods_json = str([(round(s, 3), round(e, 3)) for s, e in periods]).replace("'", '"')
        
        display_name = p.get('display_name', p['name'])
        # Truncate display name for the label but keep full in title
        display_name_short = display_name[:30] if len(display_name) > 30 else display_name
        
        html += f'''            <div class="process-row" data-name="{p['name']}" data-displayname="{display_name}" data-pid="{p['pid']}" data-ppid="{p.get('ppid', '')}" data-start="{p['start']:.3f}" data-end="{p['end']:.3f}" data-duration="{p['duration']:.3f}" data-periods='{periods_json}'>
                <span class="process-name" title="{display_name}{periods_info}">{display_name_short}</span>
                <span class="process-pid" title="PID">({p['pid']})</span>
                <span class="process-ppid" title="PPID">({p.get('ppid', '')})</span>
                <div class="process-bar-container">
{bars_html}                    <span class="duration-label" style="left: calc({label_left}% + 5px);">{dur_text}{periods_info}</span>
                </div>
            </div>
'''
    
    # Generate CPU and IO data as JavaScript arrays
    cpu_js = "[\n"
    for d in cpu_data:
        cpu_js += f"            {{time: {d['time']:.2f}, cpu: {d['cpu']:.1f}, user: {d['user']:.1f}, system: {d['system']:.1f}, iowait: {d['iowait']:.1f}}},\n"
    cpu_js += "        ]"
    
    io_js = "[\n"
    max_io = max((d['read'] + d['write'] for d in io_data), default=1) if io_data else 1
    for d in io_data:
        io_js += f"            {{time: {d['time']:.2f}, read: {d['read']}, write: {d['write']}}},\n"
    io_js += "        ]"
    
    html += f'''        </div>
    </div>
    
    <div class="tooltip" id="tooltip"></div>
    
    <script>
        const processes = {len(process_list)};
        const minTime = {min_time};
        const maxTime = {max_time};
        const cpuData = {cpu_js};
        const ioData = {io_js};
        const maxIO = {max_io};
        
        const tooltip = document.getElementById('tooltip');
        let currentRow = null;
        
        function showTooltip(row, event) {{
            const name = row.dataset.name;
            const displayName = row.dataset.displayname || name;
            const pid = row.dataset.pid;
            const ppid = row.dataset.ppid;
            const start = parseFloat(row.dataset.start);
            const end = parseFloat(row.dataset.end);
            const duration = parseFloat(row.dataset.duration);
            const periodsStr = row.dataset.periods;
            
            let durText = duration >= 0.1 ? duration.toFixed(2) + 's' : (duration * 1000).toFixed(0) + 'ms';
            let html = `<strong>${{displayName}}</strong><br>PID: ${{pid}} (PPID: ${{ppid}})<br>First seen: ${{start.toFixed(2)}}s<br>Last seen: ${{end.toFixed(2)}}s<br>Active duration: ${{durText}}`;
            
            // Parse and display periods if multiple
            try {{
                const periods = JSON.parse(periodsStr);
                if (periods && periods.length > 1) {{
                    html += `<br><br><em>Active periods (${{periods.length}}):</em>`;
                    periods.slice(0, 5).forEach((p, i) => {{
                        const pDur = p[1] - p[0];
                        const pDurText = pDur >= 0.1 ? pDur.toFixed(2) + 's' : (pDur * 1000).toFixed(0) + 'ms';
                        html += `<br>&nbsp;&nbsp;${{i+1}}. ${{p[0].toFixed(2)}}s - ${{p[1].toFixed(2)}}s (${{pDurText}})`;
                    }});
                    if (periods.length > 5) {{
                        html += `<br>&nbsp;&nbsp;... and ${{periods.length - 5}} more`;
                    }}
                }}
            }} catch(e) {{}}
            
            tooltip.innerHTML = html;
            tooltip.style.display = 'block';
            updateTooltipPosition(event);
        }}
        
        function updateTooltipPosition(event) {{
            const x = event.clientX + 15;
            const y = event.clientY + 15;
            const rect = tooltip.getBoundingClientRect();
            const maxX = window.innerWidth - rect.width - 10;
            const maxY = window.innerHeight - rect.height - 10;
            tooltip.style.left = Math.min(x, maxX) + 'px';
            tooltip.style.top = Math.min(y, maxY) + 'px';
        }}
        
        function hideTooltip() {{
            tooltip.style.display = 'none';
            currentRow = null;
        }}
        
        // Event delegation for better performance with many rows
        document.getElementById('processRows').addEventListener('mouseover', (e) => {{
            const bar = e.target.closest('.process-bar');
            if (bar) {{
                const row = bar.closest('.process-row');
                if (row && row !== currentRow) {{
                    currentRow = row;
                    showTooltip(row, e);
                }}
            }}
        }});
        
        document.getElementById('processRows').addEventListener('mouseout', (e) => {{
            const bar = e.target.closest('.process-bar');
            if (bar) {{
                const related = e.relatedTarget;
                if (!related || !related.closest || !related.closest('.process-bar')) {{
                    hideTooltip();
                }}
            }}
        }});
        
        document.addEventListener('mousemove', (e) => {{
            if (tooltip.style.display === 'block') {{
                updateTooltipPosition(e);
            }}
        }});
        
        function parseSearchQuery(query) {{
            query = query.trim().toLowerCase();
            if (!query) return null;
            
            // Check if it's an OR query (contains |)
            if (query.includes('|')) {{
                const terms = query.split('|').map(t => t.trim()).filter(t => t);
                return {{ type: 'OR', terms: terms.map(t => parseSearchTerm(t)) }};
            }}
            // Check if it's an AND query (contains +)
            if (query.includes('+')) {{
                const terms = query.split('+').map(t => t.trim()).filter(t => t);
                return {{ type: 'AND', terms: terms.map(t => parseSearchTerm(t)) }};
            }}
            // Single term
            return {{ type: 'SINGLE', terms: [parseSearchTerm(query)] }};
        }}
        
        function parseSearchTerm(term) {{
            term = term.trim();
            if (term.startsWith('!')) {{
                return {{ negate: true, value: term.substring(1).trim() }};
            }}
            return {{ negate: false, value: term }};
        }}
        
        function matchesTerm(text, term) {{
            const matches = text.includes(term.value);
            return term.negate ? !matches : matches;
        }}
        
        function matchesSearch(name, displayName, pid, query) {{
            if (!query) return true;
            
            // Search in both original name, display name, and PID
            const searchText = name + ' ' + displayName + ' ' + pid;
            
            if (query.type === 'OR') {{
                return query.terms.some(term => matchesTerm(searchText, term));
            }}
            if (query.type === 'AND') {{
                return query.terms.every(term => matchesTerm(searchText, term));
            }}
            // SINGLE
            return matchesTerm(searchText, query.terms[0]);
        }}
        
        function updateVisibility() {{
            const searchInput = document.getElementById('search').value;
            const query = parseSearchQuery(searchInput);
            const minDur = parseFloat(document.getElementById('filterDuration').value);
            const rows = document.querySelectorAll('.process-row');
            let visible = 0;
            
            rows.forEach(row => {{
                const name = row.dataset.name.toLowerCase();
                const displayName = (row.dataset.displayname || '').toLowerCase();
                const pid = row.dataset.pid;
                const duration = parseFloat(row.dataset.duration);
                
                const matchesSearchResult = matchesSearch(name, displayName, pid, query);
                const matchesDuration = duration >= minDur;
                
                if (matchesSearchResult && matchesDuration) {{
                    row.classList.remove('hidden');
                    row.classList.toggle('highlight', query !== null);
                    visible++;
                }} else {{
                    row.classList.add('hidden');
                    row.classList.remove('highlight');
                }}
            }});
            
            document.getElementById('visibleCount').textContent = visible;
        }}
        
        function sortRows() {{
            const container = document.getElementById('processRows');
            const rows = Array.from(container.querySelectorAll('.process-row'));
            const sortBy = document.getElementById('sortBy').value;
            
            rows.sort((a, b) => {{
                switch(sortBy) {{
                    case 'start': return parseFloat(a.dataset.start) - parseFloat(b.dataset.start);
                    case 'duration': return parseFloat(b.dataset.duration) - parseFloat(a.dataset.duration);
                    case 'name': return a.dataset.name.localeCompare(b.dataset.name);
                    case 'pid': return parseInt(a.dataset.pid) - parseInt(b.dataset.pid);
                }}
            }});
            
            rows.forEach(row => container.appendChild(row));
        }}
        
        function resetFilters() {{
            document.getElementById('search').value = '';
            document.getElementById('sortBy').value = 'start';
            document.getElementById('filterDuration').value = '0';
            sortRows();
            updateVisibility();
        }}
        
        function exportVisible() {{
            const rows = document.querySelectorAll('.process-row:not(.hidden)');
            let csv = 'Name,PID,PPID,Start(s),Duration(s)\\n';
            rows.forEach(row => {{
                csv += `${{row.dataset.name}},${{row.dataset.pid}},${{row.dataset.ppid}},${{row.dataset.start}},${{row.dataset.duration}}\\n`;
            }});
            
            const blob = new Blob([csv], {{ type: 'text/csv' }});
            const url = URL.createObjectURL(blob);
            const a = document.createElement('a');
            a.href = url;
            a.download = 'bootchart_processes.csv';
            a.click();
        }}
        
        document.getElementById('search').addEventListener('input', updateVisibility);
        document.getElementById('sortBy').addEventListener('change', () => {{ sortRows(); updateVisibility(); }});
        document.getElementById('filterDuration').addEventListener('change', updateVisibility);
        
        // Draw CPU graph
        function drawCPUGraph() {{
            const canvas = document.getElementById('cpuCanvas');
            const ctx = canvas.getContext('2d');
            const rect = canvas.getBoundingClientRect();
            canvas.width = rect.width * window.devicePixelRatio;
            canvas.height = rect.height * window.devicePixelRatio;
            ctx.scale(window.devicePixelRatio, window.devicePixelRatio);
            
            const w = rect.width;
            const h = rect.height;
            const padding = {{ left: 40, right: 10, top: 10, bottom: 25 }};
            const graphW = w - padding.left - padding.right;
            const graphH = h - padding.top - padding.bottom;
            
            // Clear
            ctx.fillStyle = '#fafafa';
            ctx.fillRect(0, 0, w, h);
            
            // Draw grid
            ctx.strokeStyle = '#e0e0e0';
            ctx.lineWidth = 1;
            for (let i = 0; i <= 4; i++) {{
                const y = padding.top + (graphH * i / 4);
                ctx.beginPath();
                ctx.moveTo(padding.left, y);
                ctx.lineTo(w - padding.right, y);
                ctx.stroke();
                
                ctx.fillStyle = '#888';
                ctx.font = '10px sans-serif';
                ctx.textAlign = 'right';
                ctx.fillText((100 - i * 25) + '%', padding.left - 5, y + 3);
            }}
            
            // Time labels
            ctx.textAlign = 'center';
            const duration = maxTime - minTime;
            for (let t = Math.ceil(minTime); t <= maxTime; t += Math.ceil(duration / 8)) {{
                const x = padding.left + ((t - minTime) / duration) * graphW;
                ctx.fillText(t + 's', x, h - 5);
            }}
            
            if (cpuData.length < 2) {{
                ctx.fillStyle = '#888';
                ctx.textAlign = 'center';
                ctx.fillText('No CPU data available', w / 2, h / 2);
                return;
            }}
            
            // Draw stacked area chart
            const duration2 = maxTime - minTime;
            
            // I/O Wait (bottom layer)
            ctx.beginPath();
            ctx.moveTo(padding.left, padding.top + graphH);
            cpuData.forEach(d => {{
                const x = padding.left + ((d.time - minTime) / duration2) * graphW;
                const y = padding.top + graphH - (d.iowait / 100) * graphH;
                ctx.lineTo(x, y);
            }});
            ctx.lineTo(padding.left + graphW, padding.top + graphH);
            ctx.closePath();
            ctx.fillStyle = 'rgba(255, 153, 0, 0.7)';
            ctx.fill();
            
            // System (middle layer)
            ctx.beginPath();
            ctx.moveTo(padding.left, padding.top + graphH);
            cpuData.forEach(d => {{
                const x = padding.left + ((d.time - minTime) / duration2) * graphW;
                const y = padding.top + graphH - ((d.iowait + d.system) / 100) * graphH;
                ctx.lineTo(x, y);
            }});
            for (let i = cpuData.length - 1; i >= 0; i--) {{
                const d = cpuData[i];
                const x = padding.left + ((d.time - minTime) / duration2) * graphW;
                const y = padding.top + graphH - (d.iowait / 100) * graphH;
                ctx.lineTo(x, y);
            }}
            ctx.closePath();
            ctx.fillStyle = 'rgba(220, 57, 18, 0.7)';
            ctx.fill();
            
            // User (top layer)
            ctx.beginPath();
            ctx.moveTo(padding.left, padding.top + graphH);
            cpuData.forEach(d => {{
                const x = padding.left + ((d.time - minTime) / duration2) * graphW;
                const y = padding.top + graphH - ((d.iowait + d.system + d.user) / 100) * graphH;
                ctx.lineTo(x, y);
            }});
            for (let i = cpuData.length - 1; i >= 0; i--) {{
                const d = cpuData[i];
                const x = padding.left + ((d.time - minTime) / duration2) * graphW;
                const y = padding.top + graphH - ((d.iowait + d.system) / 100) * graphH;
                ctx.lineTo(x, y);
            }}
            ctx.closePath();
            ctx.fillStyle = 'rgba(51, 102, 204, 0.7)';
            ctx.fill();
        }}
        
        // Draw I/O graph
        function drawIOGraph() {{
            const canvas = document.getElementById('ioCanvas');
            const ctx = canvas.getContext('2d');
            const rect = canvas.getBoundingClientRect();
            canvas.width = rect.width * window.devicePixelRatio;
            canvas.height = rect.height * window.devicePixelRatio;
            ctx.scale(window.devicePixelRatio, window.devicePixelRatio);
            
            const w = rect.width;
            const h = rect.height;
            const padding = {{ left: 50, right: 10, top: 10, bottom: 25 }};
            const graphW = w - padding.left - padding.right;
            const graphH = h - padding.top - padding.bottom;
            
            // Clear
            ctx.fillStyle = '#fafafa';
            ctx.fillRect(0, 0, w, h);
            
            if (ioData.length < 2) {{
                ctx.fillStyle = '#888';
                ctx.font = '11px sans-serif';
                ctx.textAlign = 'center';
                ctx.fillText('No I/O data available', w / 2, h / 2);
                return;
            }}
            
            // Find max value
            let maxVal = 0;
            ioData.forEach(d => {{
                maxVal = Math.max(maxVal, d.read, d.write);
            }});
            if (maxVal === 0) maxVal = 1;
            
            // Draw grid
            ctx.strokeStyle = '#e0e0e0';
            ctx.lineWidth = 1;
            for (let i = 0; i <= 4; i++) {{
                const y = padding.top + (graphH * i / 4);
                ctx.beginPath();
                ctx.moveTo(padding.left, y);
                ctx.lineTo(w - padding.right, y);
                ctx.stroke();
                
                ctx.fillStyle = '#888';
                ctx.font = '10px sans-serif';
                ctx.textAlign = 'right';
                const val = Math.round(maxVal * (4 - i) / 4);
                ctx.fillText(val, padding.left - 5, y + 3);
            }}
            
            // Time labels
            ctx.textAlign = 'center';
            const duration = maxTime - minTime;
            for (let t = Math.ceil(minTime); t <= maxTime; t += Math.ceil(duration / 8)) {{
                const x = padding.left + ((t - minTime) / duration) * graphW;
                ctx.fillText(t + 's', x, h - 5);
            }}
            
            const duration2 = maxTime - minTime;
            
            // Draw read line
            ctx.beginPath();
            ctx.strokeStyle = '#109618';
            ctx.lineWidth = 1.5;
            ioData.forEach((d, i) => {{
                const x = padding.left + ((d.time - minTime) / duration2) * graphW;
                const y = padding.top + graphH - (d.read / maxVal) * graphH;
                if (i === 0) ctx.moveTo(x, y);
                else ctx.lineTo(x, y);
            }});
            ctx.stroke();
            
            // Draw write line
            ctx.beginPath();
            ctx.strokeStyle = '#990099';
            ctx.lineWidth = 1.5;
            ioData.forEach((d, i) => {{
                const x = padding.left + ((d.time - minTime) / duration2) * graphW;
                const y = padding.top + graphH - (d.write / maxVal) * graphH;
                if (i === 0) ctx.moveTo(x, y);
                else ctx.lineTo(x, y);
            }});
            ctx.stroke();
        }}
        
        // Initial draw
        drawCPUGraph();
        drawIOGraph();
        
        // Redraw on resize
        window.addEventListener('resize', () => {{
            drawCPUGraph();
            drawIOGraph();
        }});
    </script>
</body>
</html>'''
    
    with open(output_file, 'w') as f:
        f.write(html)
    
    return True

def main():
    if len(sys.argv) < 2:
        print("Usage: ./pybootchartgui_detailed.py <bootlog.tgz> [output.svg|.html|.png|.pdf]")
        print("")
        print("Output formats:")
        print("  .html - Interactive HTML with search and filtering (recommended)")
        print("  .svg  - Static SVG image")
        print("  .png  - Static PNG image")
        print("  .pdf  - Static PDF document")
        sys.exit(1)
    
    bootchart_path = sys.argv[1]
    
    if len(sys.argv) >= 3:
        output_file = sys.argv[2]
        if output_file.endswith('.html'):
            output_format = 'html'
        elif output_file.endswith('.png'):
            output_format = 'png'
        elif output_file.endswith('.pdf'):
            output_format = 'pdf'
        else:
            output_format = 'svg'
    else:
        output_file = bootchart_path.replace('.tgz', '_detailed.html')
        output_format = 'html'
    
    print(f"Loading bootchart from: {bootchart_path}")
    processes, header, cpu_data, io_data = load_bootchart(bootchart_path)
    
    print(f"Found {len(processes)} processes, {len(cpu_data)} CPU samples, {len(io_data)} I/O samples")
    print(f"Generating {output_format.upper()} chart: {output_file}")
    
    if output_format == 'html':
        success = render_html_chart(processes, header, output_file, cpu_data, io_data)
    else:
        success = render_detailed_chart(processes, header, output_file, output_format)
    
    if success:
        print(f"Done! Chart saved to: {output_file}")
    else:
        print("Failed to render chart")
        sys.exit(1)

if __name__ == '__main__':
    main()
