/*
* <:copyright-BRCM:2026:proprietary:standard
*
*    Copyright (c) 2026 Broadcom
*    All Rights Reserved
*
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*
*  Except as expressly set forth in the Authorized License,
*
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
*
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
*
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
:>
*/

/******************************************************************************
 * Copyright (C) 2022 Broadcom.
 * The term "Broadcom" refers to Broadcom Inc. and/or its subsidiaries.
 * See broadcom-bas-license.txt for terms and conditions.
 * Adapted from bas.bphy eyescope-result-dashboard.js for local ONU HTTPD.
 ******************************************************************************/
/* global Chart */
(function () {
    'use strict';

    var sourceJsonData = null;
    var busy = false;
    var stopped = false;
    var pollTimer = null;
    var sessionKey = document.getElementById('eyeControls').getAttribute('data-session-key');
    var maxAxisPoints = 256;
    var maxResponseSize = 250000; // HTTPD_BUFLEN_250K
    var pollLimitMs = 120000;

    function control(id) { return document.getElementById(id); }
    function status(text) { control('eyeStatus').textContent = text; }

    function disableControls(value) {
        busy = value;
        control('genButton').disabled = value;
        control('contourPic').disabled = value;
        control('heatmapPic').disabled = value;
        control('contourDepth').disabled = value || !control('contourPic').checked;
        control('contourType').disabled = value || !control('contourPic').checked;
        control('heatmapStyle').disabled = value || !control('heatmapPic').checked;
    }

    function validEye(data) {
        if (!data || data.result !== 'ok' || !data.eye) { return false; }
        var eye = data.eye;
        function validAxis(axis) {
            return Array.isArray(axis) && axis.length >= 2 && axis.length <= maxAxisPoints &&
                axis.every(function (v, i) {
                    return typeof v === 'number' && isFinite(v) && (i === 0 || v > axis[i - 1]);
                });
        }
        return validAxis(eye.phase) && validAxis(eye.voffset) &&
            Array.isArray(eye.ber) && eye.ber.length === eye.voffset.length &&
            eye.ber.every(function (row) {
                return Array.isArray(row) && row.length === eye.phase.length &&
                    row.every(function (v) {
                        return typeof v === 'number' && isFinite(v) && v >= 0 && v <= 1;
                    });
            });
    }

    function request(query) {
        return fetch('eyescope.cmd?' + query, {
            credentials: 'same-origin', cache: 'no-store'
        }).then(function (response) {
            if (!response.ok) { throw new Error('HTTP ' + response.status); }
            return response.text();
        }).then(function (text) {
            if (text.length > maxResponseSize) { throw new Error('Eye data is too large.'); }
            try { return JSON.parse(text); }
            catch (e) { throw new Error('Invalid response or expired session. Reload this page and try again.'); }
        });
    }

    // Reuse the HTTPD Chart.js instance infrastructure; only the two eye layers
    // and their colorbars are custom canvas drawing, local to this chart.
    var chart = null;
    var eyeImage = null;
    var contourLevels = [];
    var contourLegend = null;
    var fullRange = null;
    var dataRange = null;
    var viewport = null;
    var drag = null;
    var heatColors = [[0,255,255,255], [0.0078,0,230,102], [0.0156,0,128,180],
        [0.0273,0,26,255], [0.0469,102,0,255], [0.0664,205,0,205],
        [0.0898,255,0,128], [0.1289,255,0,0], [0.1563,255,64,0],
        [0.2266,255,128,0], [0.2813,255,192,0], [0.3906,255,255,0],
        [0.5469,255,255,128], [0.6289,205,77,0], [0.7422,167,41,0],
        [0.8594,128,26,0], [1,0,0,0]];
    // Restore the original bas-p Jet palette and retain the added 0.25 level.
    var contourColors = [[0,0,0,131], [0.125,0,60,170], [0.375,5,255,255],
        [0.625,255,255,0], [0.875,250,0,0], [1,128,0,0]];
    var contourBarWidth = 10;
    var contourBandHeight = 8;
    var contourScale = [
        { value: 1e-6, label: '1.0e-6' },
        { value: 1e-5, label: '1.0e-5' },
        { value: 1e-4, label: '1.0e-4' },
        { value: 1e-3, label: '1.0e-3' },
        { value: 1e-2, label: '1.0e-2' },
        { value: 1e-1, label: '1.0e-1' },
        { value: 0.25, label: '2.5e-1' }
    ];
    var contourMin = Math.log10(contourScale[0].value);
    var contourMax = Math.log10(contourScale[contourScale.length - 1].value);
    contourScale.forEach(function (entry) {
        entry.log = Math.log10(entry.value);
        entry.color = colorAt(contourColors, (entry.log - contourMin) / (contourMax - contourMin));
    });

    function colorAt(stops, value) {
        value = Math.max(0, Math.min(1, value));
        var i = 1;
        while (i < stops.length - 1 && value > stops[i][0]) { i++; }
        var a = stops[i - 1], b = stops[i];
        var fraction = (value - a[0]) / (b[0] - a[0]);
        return [1, 2, 3].map(function (c) { return Math.round(a[c] + fraction * (b[c] - a[c])); });
    }

    function rgb(color) { return 'rgb(' + color.join(',') + ')'; }

    function phaseEdge(phase, i) {
        if (i === 0) { return phase[0] - (phase[1] - phase[0]) / 2; }
        if (i === phase.length) {
            return phase[i - 1] + (phase[i - 1] - phase[i - 2]) / 2;
        }
        return (phase[i - 1] + phase[i]) / 2;
    }

    // Triangle clipping gives both line and filled contours the same piecewise
    // linear interpolation. Exact-level vertices use one consistent >= rule.
    function clipAbove(vertices, level) {
        var result = [];
        for (var i = 0; i < vertices.length; i++) {
            var a = vertices[i], b = vertices[(i + 1) % vertices.length];
            var insideA = a[2] >= level, insideB = b[2] >= level;
            if (insideA) { result.push(a); }
            if (insideA !== insideB) {
                var t = (level - a[2]) / (b[2] - a[2]);
                result.push([a[0] + t * (b[0] - a[0]), a[1] + t * (b[1] - a[1]), level]);
            }
        }
        return result;
    }

    function prepareEye() {
        var eye = sourceJsonData.eye;
        var width = eye.phase.length, height = eye.voffset.length - 1;
        dataRange = { x: [phaseEdge(eye.phase, 0), phaseEdge(eye.phase, width)],
            y: [eye.voffset[0], eye.voffset[height]] };
        // Use the full sample-cell extent for both layers, including when one
        // is hidden, so toggling visibility does not change the axes or grid.
        fullRange = { x: dataRange.x.slice(), y: dataRange.y.slice() };
        viewport = { x: fullRange.x.slice(), y: fullRange.y.slice() };
        // Resample onto a uniform voltage/phase raster, so smoothing does not
        // assume that the scan coordinates themselves are uniformly spaced.
        eyeImage = document.createElement('canvas');
        eyeImage.width = Math.min(512, width * 4);
        eyeImage.height = Math.min(512, height * 4);
        var context = eyeImage.getContext('2d');
        var pixels = context.createImageData(eyeImage.width, eyeImage.height);
        var column = 0;
        for (var px = 0; px < eyeImage.width; px++) {
            var phase = dataRange.x[0] + (px + 0.5) / eyeImage.width * (dataRange.x[1] - dataRange.x[0]);
            while (column < width - 1 && phase >= phaseEdge(eye.phase, column + 1)) { column++; }
            var row = 0;
            for (var py = eyeImage.height - 1; py >= 0; py--) {
                var voltage = dataRange.y[0] + (eyeImage.height - py - 0.5) / eyeImage.height * (dataRange.y[1] - dataRange.y[0]);
                while (row < height - 1 && voltage >= eye.voffset[row + 1]) { row++; }
                var value = Math.abs(eye.ber[row + 1][column] - eye.ber[row][column]);
                var color = colorAt(heatColors, value);
                var offset = (py * eyeImage.width + px) * 4;
                pixels.data[offset] = color[0];
                pixels.data[offset + 1] = color[1];
                pixels.data[offset + 2] = color[2];
                pixels.data[offset + 3] = 230;
            }
        }
        context.putImageData(pixels, 0, 0);
        prepareContours();
    }

    function prepareContours() {
        if (!sourceJsonData) { contourLevels = []; return; }
        var eye = sourceJsonData.eye, depth = Number(control('contourDepth').value);
        var fill = control('contourType').value === 'fill';
        // Depth selects contours to draw, but never rescales their colors.
        contourLegend = { min: contourMin, max: contourMax, fill: fill };
        var levels = [];
        for (var exponent = depth; exponent < contourMax; exponent++) { levels.push(exponent); }
        levels.push(contourMax);
        // Zero errors are below the lowest displayed BER contour, not log10(0).
        var values = eye.ber.map(function (row) {
            return row.map(function (v) { return v > 0 ? Math.log10(v) : depth - 2; });
        });
        contourLevels = [];
        for (var levelIndex = 0; levelIndex < levels.length; levelIndex++) {
            var level = levels[levelIndex];
            var polygons = [], lines = [];
            for (var y = 0; y < eye.voffset.length - 1; y++) {
                for (var x = 0; x < eye.phase.length - 1; x++) {
                    var a = [eye.phase[x], eye.voffset[y], values[y][x]];
                    var b = [eye.phase[x + 1], eye.voffset[y], values[y][x + 1]];
                    var c = [eye.phase[x + 1], eye.voffset[y + 1], values[y + 1][x + 1]];
                    var d = [eye.phase[x], eye.voffset[y + 1], values[y + 1][x]];
                    [[a, b, c], [a, c, d]].forEach(function (triangle) {
                        if (fill) {
                            var polygon = clipAbove(triangle, level);
                            if (polygon.length >= 3) { polygons.push(polygon); }
                            return;
                        }
                        var crossings = [];
                        for (var i = 0; i < 3; i++) {
                            var p = triangle[i], q = triangle[(i + 1) % 3];
                            if ((p[2] >= level) !== (q[2] >= level)) {
                                var t = (level - p[2]) / (q[2] - p[2]);
                                crossings.push([p[0] + t * (q[0] - p[0]), p[1] + t * (q[1] - p[1])]);
                            }
                        }
                        if (crossings.length === 2) { lines.push(crossings); }
                    });
                }
            }
            contourLevels.push({ value: level, color: rgb(colorAt(contourColors,
                (level - contourLegend.min) / (contourLegend.max - contourLegend.min))),
                polygons: polygons, lines: lines });
        }
    }

    function drawEye(instance) {
        if (!sourceJsonData) { return; }
        var ctx = instance.ctx, area = instance.chartArea;
        var xs = instance.scales['eye-x'], ys = instance.scales['eye-y'];
        var eye = sourceJsonData.eye;
        ctx.save();
        ctx.beginPath(); ctx.rect(area.left, area.top, area.right - area.left, area.bottom - area.top); ctx.clip();
        if (control('heatmapPic').checked && eyeImage) {
            var style = control('heatmapStyle').value;
            if (style === 'false') {
                // Draw actual sample cells without raster approximation.
                for (var y = 0; y < eye.voffset.length - 1; y++) {
                    for (var x = 0; x < eye.phase.length; x++) {
                        var left = xs.getPixelForValue(phaseEdge(eye.phase, x));
                        var right = xs.getPixelForValue(phaseEdge(eye.phase, x + 1));
                        var top = ys.getPixelForValue(eye.voffset[y + 1]);
                        var bottom = ys.getPixelForValue(eye.voffset[y]);
                        ctx.fillStyle = rgb(colorAt(heatColors, Math.abs(eye.ber[y + 1][x] - eye.ber[y][x])));
                        ctx.globalAlpha = 0.9;
                        ctx.fillRect(left, top, right - left + 0.5, bottom - top + 0.5);
                    }
                }
            } else {
                ctx.imageSmoothingEnabled = true;
                ctx.imageSmoothingQuality = style === 'best' ? 'high' : 'low';
                var x0 = xs.getPixelForValue(dataRange.x[0]), x1 = xs.getPixelForValue(dataRange.x[1]);
                var y0 = ys.getPixelForValue(dataRange.y[1]), y1 = ys.getPixelForValue(dataRange.y[0]);
                ctx.drawImage(eyeImage, x0, y0, x1 - x0, y1 - y0);
            }
        }
        ctx.globalAlpha = 1;
        if (control('contourPic').checked) {
            var fill = control('contourType').value === 'fill';
            contourLevels.forEach(function (level) {
                ctx.fillStyle = ctx.strokeStyle = level.color;
                ctx.lineWidth = 3;
                ctx.beginPath();
                (fill ? level.polygons : level.lines).forEach(function (points) {
                    ctx.moveTo(xs.getPixelForValue(points[0][0]), ys.getPixelForValue(points[0][1]));
                    for (var i = 1; i < points.length; i++) {
                        ctx.lineTo(xs.getPixelForValue(points[i][0]), ys.getPixelForValue(points[i][1]));
                    }
                    if (fill) { ctx.closePath(); }
                });
                if (fill) { ctx.globalAlpha = 0.55; ctx.fill(); }
                else { ctx.stroke(); }
            });
        }
        ctx.restore();
    }

    function drawColorbars(instance) {
        var ctx = instance.ctx, area = instance.chartArea;
        ctx.save(); ctx.font = '12px Arial'; ctx.fillStyle = '#555';
        if (!sourceJsonData) {
            ctx.textAlign = 'center';
            ctx.fillText(busy ? 'Scanning...' : 'Please click Generate Eye',
                (area.left + area.right) / 2, (area.top + area.bottom) / 2);
            ctx.restore(); return;
        }
        if (control('heatmapPic').checked) {
            var top = area.top - 55, width = area.right - area.left;
            var gradient = ctx.createLinearGradient(area.left, 0, area.right, 0);
            heatColors.forEach(function (c) { gradient.addColorStop(c[0], rgb(c.slice(1))); });
            ctx.fillStyle = gradient; ctx.fillRect(area.left, top, width, 10);
            ctx.fillStyle = '#555'; ctx.textAlign = 'left'; ctx.fillText('EyeView (|ΔBER|)', area.left, top - 10);
            for (var i = 0; i <= 5; i++) {
                ctx.textAlign = i === 0 ? 'left' : i === 5 ? 'right' : 'center';
                ctx.fillText((i / 5).toFixed(1), area.left + width * i / 5, top + 28);
            }
        }
        if (control('contourPic').checked && contourLegend) {
            var left = area.right + 22, height = area.bottom - area.top;
            var lower = contourLegend.min, upper = contourLegend.max;
            ctx.fillStyle = '#fff'; ctx.fillRect(left, area.top, contourBarWidth, height);
            contourScale.forEach(function (entry, index) {
                ctx.fillStyle = rgb(entry.color);
                if (contourLegend.fill) {
                    var bandLow = index === 0 ? lower : (contourScale[index - 1].log + entry.log) / 2;
                    var bandHigh = index === contourScale.length - 1 ? upper : (entry.log + contourScale[index + 1].log) / 2;
                    var top = area.bottom - (bandHigh - lower) / (upper - lower) * height;
                    ctx.fillRect(left, top, contourBarWidth, (bandHigh - bandLow) / (upper - lower) * height);
                } else {
                    var y = area.bottom - (entry.log - lower) / (upper - lower) * height;
                    ctx.fillRect(left, Math.max(area.top, Math.min(area.bottom - contourBandHeight,
                        y - contourBandHeight / 2)), contourBarWidth, contourBandHeight);
                }
            });
            ctx.strokeStyle = '#444'; ctx.lineWidth = 1;
            ctx.strokeRect(left, area.top, contourBarWidth, height);
            ctx.fillStyle = '#555'; ctx.textAlign = 'left'; ctx.fillText('contour', left - 4, area.top - 12);
            contourScale.forEach(function (entry, index) {
                ctx.textBaseline = index === contourScale.length - 1 ? 'top' : index === 0 ? 'bottom' : 'middle';
                ctx.fillText(entry.label, left + contourBarWidth + 6,
                    area.bottom - (entry.log - lower) / (upper - lower) * height);
            });
        }
        ctx.restore();
    }

    function axisTicks(scale) {
        var horizontal = scale.isHorizontal();
        var ticks;
        // bas-p declares these X ticks independently of the measured bounds.
        // Keep that labelling on the full view without expanding the viewport.
        if (horizontal && fullRange && viewport.x[0] === fullRange.x[0] && viewport.x[1] === fullRange.x[1]) {
            ticks = [-0.6, -0.4, -0.2, 0, 0.2, 0.4, 0.6].filter(function (value) {
                return value >= scale.min && value <= scale.max;
            });
            if (ticks.length >= 2) { return ticks; }
        }
        // Pick regular interior ticks for Y and for a zoomed-in X view.
        // Sampling endpoints are bounds, not extra ticks to squeeze in.
        var rough = (scale.max - scale.min) / (horizontal ? 6 : 8);
        var power = Math.pow(10, Math.floor(Math.log10(rough)));
        var fraction = rough / power;
        var step = (fraction < 1.5 ? 1 : fraction < 3 ? 2 : fraction < 7 ? 5 : 10) * power;
        var first = Math.ceil(scale.min / step), last = Math.floor(scale.max / step);
        ticks = [];
        for (var i = first; i <= last; i++) { ticks.push(Number((i * step).toPrecision(12))); }
        return horizontal ? ticks : ticks.reverse();
    }

    function axisTick(value) {
        return String(Number(Number(value).toPrecision(10)));
    }

    function createEyeDiagramPicture() {
        if (!chart) {
            chart = new Chart(control('eyeCanvas').getContext('2d'), {
                type: 'scatter', data: { datasets: [] },
                plugins: [{ beforeDraw: drawEye, afterDraw: drawColorbars }],
                options: {
                    responsive: true, maintainAspectRatio: false,
                    animation: { duration: 0 }, responsiveAnimationDuration: 0,
                    legend: { display: false }, tooltips: { enabled: false }, events: [],
                    // Reserve the colorbars even when their layers are hidden.
                    layout: { padding: { top: 85, right: 95, bottom: 8, left: 8 } },
                    scales: {
                        xAxes: [{ id: 'eye-x', type: 'linear', position: 'bottom', afterBuildTicks: axisTicks,
                            scaleLabel: { display: true, labelString: 'Unit Interval (UI)', fontSize: 13 },
                            ticks: { min: -0.5, max: 0.5, maxTicksLimit: 7, fontSize: 11, callback: axisTick },
                            gridLines: { color: 'rgba(0,0,0,0.12)', zeroLineColor: 'rgba(0,0,0,0.2)' } }],
                        yAxes: [{ id: 'eye-y', type: 'linear', position: 'left', afterBuildTicks: axisTicks,
                            scaleLabel: { display: true, labelString: 'Threshold Level (mV)', fontSize: 13 },
                            ticks: { min: -200, max: 200, maxTicksLimit: 9, fontSize: 11, callback: axisTick },
                            gridLines: { color: 'rgba(0,0,0,0.12)', zeroLineColor: 'rgba(0,0,0,0.2)' } }]
                    }
                }
            });
            bindEyeInteraction();
        }
        var ranges = viewport || { x: [-0.5, 0.5], y: [-200, 200] };
        var xticks = chart.options.scales.xAxes[0].ticks, yticks = chart.options.scales.yAxes[0].ticks;
        xticks.min = ranges.x[0]; xticks.max = ranges.x[1];
        yticks.min = ranges.y[0]; yticks.max = ranges.y[1];
        chart.update(0);
        return Promise.resolve();
    }

    function canvasPoint(event) {
        var bounds = chart.canvas.getBoundingClientRect();
        return { x: (event.clientX - bounds.left) * chart.width / bounds.width,
            y: (event.clientY - bounds.top) * chart.height / bounds.height };
    }

    function insidePlot(point) {
        var a = chart.chartArea;
        return point.x >= a.left && point.x <= a.right && point.y >= a.top && point.y <= a.bottom;
    }

    function limitedRange(range, full) {
        var span = Math.min(range[1] - range[0], full[1] - full[0]);
        var lower = Math.max(full[0], Math.min(full[1] - span, range[0]));
        return [lower, lower + span];
    }

    function bindEyeInteraction() {
        var canvas = chart.canvas;
        canvas.addEventListener('wheel', function (event) {
            if (!sourceJsonData || busy) { return; }
            var p = canvasPoint(event);
            if (!insidePlot(p)) { return; }
            event.preventDefault();
            ['x', 'y'].forEach(function (axis) {
                var anchor = chart.scales['eye-' + axis].getValueForPixel(p[axis]);
                var scale = event.deltaY < 0 ? 0.8 : 1.25;
                var current = viewport[axis];
                if ((current[1] - current[0]) * scale < (fullRange[axis][1] - fullRange[axis][0]) / 100) { return; }
                viewport[axis] = limitedRange([anchor + (current[0] - anchor) * scale,
                    anchor + (current[1] - anchor) * scale], fullRange[axis]);
            });
            createEyeDiagramPicture();
        }, { passive: false });
        canvas.addEventListener('pointerdown', function (event) {
            if (!sourceJsonData || busy || event.button !== 0) { return; }
            var point = canvasPoint(event);
            if (!insidePlot(point)) { return; }
            drag = { point: point, x: viewport.x.slice(), y: viewport.y.slice() };
            canvas.setPointerCapture(event.pointerId);
        });
        canvas.addEventListener('pointermove', function (event) {
            if (!sourceJsonData || busy) { return; }
            var p = canvasPoint(event);
            var xs = chart.scales['eye-x'], ys = chart.scales['eye-y'];
            if (drag) {
                var dx = xs.getValueForPixel(drag.point.x) - xs.getValueForPixel(p.x);
                var dy = ys.getValueForPixel(drag.point.y) - ys.getValueForPixel(p.y);
                viewport.x = limitedRange([drag.x[0] + dx, drag.x[1] + dx], fullRange.x);
                viewport.y = limitedRange([drag.y[0] + dy, drag.y[1] + dy], fullRange.y);
                createEyeDiagramPicture();
            }
            if (!insidePlot(p)) { control('eyeCursor').textContent = ''; return; }
            var phase = xs.getValueForPixel(p.x), voltage = ys.getValueForPixel(p.y);
            if (phase < dataRange.x[0] || phase > dataRange.x[1] ||
                voltage < dataRange.y[0] || voltage > dataRange.y[1]) {
                control('eyeCursor').textContent = 'No sample at this position'; return;
            }
            var eye = sourceJsonData.eye, x = 0, y = 0;
            while (x < eye.phase.length - 1 && phase >= phaseEdge(eye.phase, x + 1)) { x++; }
            while (y < eye.voffset.length - 2 && voltage >= eye.voffset[y + 1]) { y++; }
            var berRow = Math.abs(voltage - eye.voffset[y]) < Math.abs(voltage - eye.voffset[y + 1]) ? y : y + 1;
            control('eyeCursor').textContent = phase.toFixed(3) + ' UI · ' + voltage.toFixed(1) + ' mV · BER ' +
                eye.ber[berRow][x].toExponential(2) + ' · |ΔBER| ' + Math.abs(eye.ber[y + 1][x] - eye.ber[y][x]).toExponential(2);
        });
        function endDrag() { drag = null; }
        canvas.addEventListener('pointerup', endDrag);
        canvas.addEventListener('pointercancel', endDrag);
        canvas.addEventListener('lostpointercapture', endDrag);
        canvas.addEventListener('pointerleave', function () { control('eyeCursor').textContent = ''; });
    }

    function clearEyeData() {
        clearTimeout(pollTimer);
        pollTimer = null;
        sourceJsonData = null;
        eyeImage = null;
        contourLevels = [];
        contourLegend = null;
        fullRange = dataRange = viewport = drag = null;
        control('eyeCursor').textContent = '';
        control('eyeMetaData').value = '';
        control('eyeMetaDataCard').hidden = true;
        control('displayMetaData').disabled = true;
        control('displayMetaData').textContent = 'Expand metadata';
        control('displayMetaData').setAttribute('aria-expanded', 'false');
        return createEyeDiagramPicture();
    }

    function fail(error) {
        if (stopped) { return; }
        disableControls(false);
        status(error.message || 'Eye scan failed. Please try again.');
    }

    function formatEyeMetadata(data) {
        var eye = data.eye;
        var widths = eye.phase.map(function () { return 0; });
        var cells = eye.ber.map(function (row) {
            return row.map(function (value, column) {
                var text = JSON.stringify(value);
                widths[column] = Math.max(widths[column], text.length);
                return text;
            });
        });
        var rows = cells.map(function (row) {
            return '      [' + row.map(function (text, column) {
                return text.padStart(widths[column], ' ');
            }).join(', ') + ']';
        });
        return '{\n  "result": ' + JSON.stringify(data.result) + ',\n  "eye": {\n' +
            '    "phase": [' + eye.phase.map(function (value) { return JSON.stringify(value); }).join(', ') + '],\n' +
            '    "voffset": [' + eye.voffset.map(function (value) { return JSON.stringify(value); }).join(', ') + '],\n' +
            '    "ber": [\n' + rows.join(',\n') + '\n    ]\n  }\n}';
    }

    function poll(startTime) {
        if (stopped) { return; }
        request('action=view').then(function (data) {
            if (stopped) { return; }
            if (data.result === 'running') {
                if (Date.now() - startTime >= pollLimitMs) {
                    throw new Error('Eye scan timed out. Please try Generate Eye again.');
                }
                pollTimer = setTimeout(function () { poll(startTime); }, 1000);
                return;
            }
            if (!validEye(data)) { throw new Error('Eye scan failed or returned invalid data.'); }
            sourceJsonData = data;
            prepareEye();
            control('eyeMetaData').value = formatEyeMetadata(data);
            control('displayMetaData').disabled = false;
            return createEyeDiagramPicture().then(function () {
                status('Picture is ready.');
                disableControls(false);
            });
        })['catch'](fail);
    }

    control('genButton').addEventListener('click', function () {
        if (busy) { return; }
        disableControls(true);
        status('Loading data from ONU...');
        clearEyeData().then(function () {
            if (stopped) { return; }
            return request('action=start&sessionKey=' + encodeURIComponent(sessionKey));
        }).then(function (data) {
            if (stopped) { return; }
            if (Number.isInteger(data.sessionKey) && data.sessionKey !== 0) {
                sessionKey = String(data.sessionKey);
            }
            if (data.result !== 'running') { throw new Error('Unable to start eye scan. Please try again.'); }
            poll(Date.now());
        })['catch'](fail);
    });

    ['contourDepth', 'contourType', 'heatmapStyle', 'contourPic', 'heatmapPic'].forEach(function (id) {
        control(id).addEventListener('change', function () {
            disableControls(false);
            if (sourceJsonData) {
                if (id === 'contourDepth' || id === 'contourType') { prepareContours(); }
                createEyeDiagramPicture()['catch'](fail);
            }
        });
    });
    control('displayMetaData').addEventListener('click', function () {
        var card = control('eyeMetaDataCard');
        card.hidden = !card.hidden;
        this.textContent = card.hidden ? 'Expand metadata' : 'Compress metadata';
        this.setAttribute('aria-expanded', String(!card.hidden));
    });
    window.addEventListener('pagehide', function () {
        stopped = true;
        clearTimeout(pollTimer);
        if (chart) { chart.destroy(); chart = null; }
    });

    if (typeof Chart === 'undefined') {
        control('genButton').disabled = true;
        status('Unable to load the eye diagram library.');
        return;
    }
    // Refresh starts with an empty view; only Generate Eye requests scan data.
    clearEyeData()['catch'](fail);
}());
