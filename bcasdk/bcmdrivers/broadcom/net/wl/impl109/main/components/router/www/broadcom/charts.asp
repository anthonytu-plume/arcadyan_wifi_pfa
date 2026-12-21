<!--
Copyright (C) 2026, Broadcom. All Rights Reserved.

Permission to use, copy, modify, and/or distribute this software for any
purpose with or without fee is hereby granted, provided that the above
copyright notice and this permission notice appear in all copies.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

<<Broadcom-WL-IPTag/Dual:>>

$Id$
-->

<!DOCTYPE html>
<html>
<head>
  <meta charset="ISO-8859-1">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <script src="chart.umd.js"></script>
  <title>Charts</title>

  <style>
    div.container {
      margin-bottom: 20px;
    }

    .collapsible {
      background-color: #eee;
      color: black;
      cursor: pointer;
      padding: 18px;
      width: 100%;
      border: none;
      text-align: left;
      outline: none;
      font-size: 24px;
    }

    .active, .collapsible:hover {
      background-color: #bbb;
    }

    .collapsible:after {
      content: '\002B';
      color: black;
      font-weight: bold;
      float: right;
      margin-left: 5px;
    }

    .active:after {
      content: '\2212';
    }

    .collapsible-content {
      padding: 0 18px;
      max-height: 0;
      overflow: hidden;
      transition: max-height 200ms ease-out;
      background-color: #eee;
    }

    hr {
      border: 0.5px solid #cccccc;
    }

    label {
      display: inline-block;
      border: 1px solid #cccccc;
      font-size: 14px;
      background-color: #f0f0f0;
      line-height: 30px;
      padding: 0 6px;
      height: 30px;
      border-radius: 0 4px 4px 0;
      box-sizing: border-box;
    }
  </style>

</head>

<body>

<div class="container">
  <div>
    <canvas id="chart"></canvas>
  </div>
</div>

<button class="collapsible"></button>
<div class="collapsible-content">
  <div class="container">
    <p>
      <span>
        <label>Command
          <input type="text" id="input_command" title="Command to run" />
        </label>
      </span>
      <span style="margin-left:20px">
        <label>Y axis
          <input type="text" id="input_yaxis_title" title="Optional title of the Y axis" size="10" />
        </label>
      </span>
      <span style="margin-left:20px">
        <label>Y axis tick exp.
          <input type="text" id="input_yaxis_tick_exp" title="Optional Y axis tick expression, e.g. &quot;Math.round(value / 1024) + ' kB'&quot; to convert to kB" />
        </label>
      </span>
      <span style="margin-left:20px">
        <label>
          <input type="checkbox" id="input_show_points" title="If checked, interactive data points are shown" checked />
          Show points
        </label>
      </span>
      <span style="margin-left:20px">
        <label>Interval [ms]
          <input type="number" id="input_interval" title="Interval in ms" min="200" max="60000" step="100" value="1000" />
        </label>
      </span>
    </p>
    </script>
  </div>
  <hr />
  <div class="container" id="series"></div>
  <div class="container">
    <p>
      <button title="Remove series" onclick="removeSeries()">-</button>
      <button title="Add series" onclick="addSeries()">+</button>
    </p>
    <hr />
    <p>
      <span>
        <button id="start_button" onclick="start()">Start</button>
        <button id="stop_button" onclick="stop()" disabled>Stop</button>
        <button onclick="clearChart()">Clear</button>
      </span>
      <span style="margin-left:20px">
        <button onclick="copyInputAsJSON()">Copy JSON to clipboard</button>
        <button onclick="parseInputFromJSON()">Parse JSON</button>
      </span>
    </p>
  </div>
</div>

<script>
  // Maximum number of series.
  const maxSeries = 100;

  // Start with empty series array.
  const dataSeries = [];

  // A reasonable qualitative palette for chart series.
  const seriesPalette = [
    '#6929c4',
    '#1192e8',
    '#005d5d',
    '#9f1853',
    '#fa4d56',
    '#570408',
    '#198038',
    '#002d9c',
    '#ee538b',
    '#b28600',
    '#009d9a',
    '#012749',
    '#8a3800',
    '#a56eff',
  ];

  let intervalMilliseconds = 1000;
  let intervalHandle = null;
  let startTimestamp = 0;

  // Start with an empty chart.
  const ctx = document.getElementById('chart');
  const chart = new Chart(ctx, {
    type: 'line',
    data: { labels: [], datasets: [] },
    options: {
      animation: { duration: 1000 },
      animations: {
        y: { duration: 0 }
      },
    },
  });

  // Adds a clock listener to the collapsible element.
  function initCollapsible() {
    const collapsible = document.getElementsByClassName('collapsible')[0];
    collapsible.addEventListener('click', function() {
      this.classList.toggle('active');
      const content = this.nextElementSibling;
      if (content.style.maxHeight) {
        content.style.maxHeight = null;
      } else {
        content.style.maxHeight = content.scrollHeight + 'px';
      }
    });
  }

  window.onload = function() {
    pageUrl = window.location.protocol + '//' + window.location.host;
    initCollapsible();
    restoreFromLocalStorage();
    if (dataSeries.length == 0) {
      addSeries();
    }
    updateSeriesElement();
  };

  // Replaces double quotes with escaped double quotes.
  function escapeHtml(str) {
    return str.replace('"', '\"');
  }

  // Updates the height of a collapsible element if it's visible.
  function updateCollapsible() {
    const collapsible = document.getElementsByClassName('collapsible')[0];
    const content = collapsible.nextElementSibling;
    if (content.style.maxHeight) {
      content.style.maxHeight = content.scrollHeight + 'px';
    }
  }

  // Updates the Series array from the user input fields.
  function updateSeriesFromInput() {
    for (let i = 0; i < dataSeries.length; i++) {
      const series = dataSeries[i];
      series.name = document.getElementById(`input_name_${i}`).value;
      series.grep = document.getElementById(`input_grep_${i}`).value;
      series.regExp = document.getElementById(`input_regexp_${i}`).value;
      series.matchGroup = document.getElementById(`input_match_group${i}`).value;
      series.delta = document.getElementById(`input_delta_${i}`).checked;
    }
  }

  // Updates the HTML element representing the series.
  function updateSeriesElement() {
    // Remove all existing elements.
    const seriesElement = document.getElementById('series');
    while (seriesElement.firstChild) {
      seriesElement.removeChild(seriesElement.lastChild);
    }

    for (let i = 0; i < dataSeries.length; i++) {
      const series = dataSeries[i];
      const seriesDiv = document.createElement('div');
      seriesDiv.innerHTML = `
        <p>
          Series #${i + 1} &mdash;
          <span>
            <label>
              Name <input type="text" id="input_name_${i}" title="Series name" size="10" value="${escapeHtml(series.name)}" />
            </label>
          </span>
          <span style="margin-left:20px">
            <label>grep <input type="text" id="input_grep_${i}" title="grep parameter" size="10" value="${escapeHtml(series.grep)}" /></label>
          </span>
          <span style="margin-left:20px">
            <label>
              RegExp <input type="text" id="input_regexp_${i}" title="RegExp to get the value" value="${escapeHtml(series.regExp)}" />
            </label>
            <label>
              Match group <input type="number" id="input_match_group${i}" title="RegExpatch group number" min="0" max="63" value="${series.matchGroup}" />
            </label>
          </span>
          <span style="margin-left:20px">
            <label>
              <input type="checkbox" id="input_delta_${i}" title="If checked, differences between adjacent values are plotted" ${series.delta ? 'checked': ''}/>Delta
            </label>
          </span>
        </p>
      `;
      seriesElement.appendChild(seriesDiv);
    }
  }

  // Adds a new series.
  function addSeries() {
    updateSeriesFromInput();

    // Create a new series object.
    // If there are data points already in other series, initialize data to that length.
    const data = new Array(chart.data.labels.length).fill(null);
    const series = {
      name: 'series ' + (dataSeries.length + 1),
      grep: '',
      regExp: '(\\d+)',
      matchGroup: 1,
      delta: false,
      lastValue: null,
      data,
    };
    dataSeries.push(series);

    updateSeriesElement();
    updateCollapsible();
  }

  // Removes the last series.
  function removeSeries(input) {
    updateSeriesFromInput();
    dataSeries.pop();
    updateSeriesElement();
    updateCollapsible();
  }

  // Saves the user input fields to the browser local storage.
  function saveToLocalStorage() {
    localStorage.clear();

    localStorage.setItem('command', document.getElementById('input_command').value);
    localStorage.setItem('yAxisTitle', document.getElementById('input_yaxis_title').value);
    localStorage.setItem('yAxisTickExp', document.getElementById('input_yaxis_tick_exp').value);
    localStorage.setItem('showPoints', document.getElementById('input_show_points').checked ? '1' : '0');
    localStorage.setItem('interval', document.getElementById('input_interval').value);

    for (let i = 0; i < dataSeries.length; i++) {
      localStorage.setItem(`series[${i}]`, JSON.stringify(dataSeries[i]));
    }
  }

  // Restores the user input fields from the browser local storage.
  function restoreFromLocalStorage() {
    document.getElementById('input_command').value = localStorage.getItem('command') ?? '';
    document.getElementById('input_yaxis_title').value = localStorage.getItem('yAxisTitle') ?? '';
    document.getElementById('input_yaxis_tick_exp').value = localStorage.getItem('yAxisTickExp') ?? '';
    document.getElementById('input_show_points').checked = localStorage.getItem('showPoints') == '1' ? true : false;
    document.getElementById('input_interval').value = localStorage.getItem('interval') ?? 1000;

    dataSeries.length = 0;
    for (let i = 0; i < maxSeries; i++) {
      jsonSeries = localStorage.getItem(`series[${i}]`);
      if (!jsonSeries) {
        break;
      }
      try {
        const series = JSON.parse(jsonSeries)
        dataSeries.push(series)
      } catch (e) {
        console.error('Error parsing series JSON: ', e.name, e.message);
        break;
      }
    }
  }

  // Copies the current form data as JSON.
  function copyInputAsJSON() {
    var value = {
      command: document.getElementById('input_command').value,
      yAxisTitle: document.getElementById('input_yaxis_title').value,
      yAxisTickExp: document.getElementById('input_yaxis_tick_exp').value,
      showPoints: document.getElementById('input_show_points').checked ? '1' : '0',
      interval: document.getElementById('input_interval').value,
      series: [],
    };

    // Add each series, removing lastValue and data.
    updateSeriesFromInput();
    for (let i = 0; i < dataSeries.length; i++) {
      let {lastValue: _, data: __, ...series} = dataSeries[i];
      value.series.push(series);
    }

    copyToClipboard(JSON.stringify(value));
  }

  // Prompts the user to paste input JSON and parses it as form data.
  function parseInputFromJSON() {
    const json = window.prompt('Input JSON to parse', '{}');

    var value;
    try {
      value = JSON.parse(json);
    } catch (e) {
      console.error('Error parsing JSON: ', e.name, e.message);
      return;
    }

    document.getElementById('input_command').value = value.command ?? '';
    document.getElementById('input_yaxis_title').value = value.yAxisTitle ?? '';
    document.getElementById('input_yaxis_tick_exp').value = value.yAxisTickExp ?? '';
    document.getElementById('input_show_points').checked = value.showPoints == '1' ? true : false;
    document.getElementById('input_interval').value = value.interval ?? 1000;

    dataSeries.length = 0;
    if (Array.isArray(value.series)) {
      value.series.forEach((series, index) => {
        series.lastValue = null;
        series.data = [];
        try {
          dataSeries.push(series)
        } catch (e) {
          console.error('Error adding series: ', e.name, e.message);
        }
      });
    }
    if (dataSeries.length == 0) {
      addSeries();
    }

    updateSeriesElement();
    updateCollapsible();
  }

  // Copies the given text to clipboard using Navigator if in secure context
  // (https), or using the "hidden text area" trick otherwise.
  async function copyToClipboard(text) {
    if (navigator.clipboard && window.isSecureContext) {
      await navigator.clipboard.writeText(text);
    } else {
      const textArea = document.createElement("textarea");
      textArea.value = text;
      textArea.style.position = "absolute";
      textArea.style.left = "-999999px";
      document.body.prepend(textArea);
      textArea.select();
      try {
        document.execCommand('copy');
      } catch (error) {
        console.error(error);
      } finally {
        textArea.remove();
      }
    }
  }

  function getTimestamp() {
    return Math.floor(Date.now() / 1000)
  }

  // Starts drawing the chart.
  function start() {
    if (intervalHandle != null) {
      return;
    }

    // Update chart Y axis options.
    const showPoints = document.getElementById('input_show_points').checked;
    const yAxisTitle = document.getElementById('input_yaxis_title').value;
    const yAxisTickExp = document.getElementById('input_yaxis_tick_exp').value;
    chart.options.scales.y = {
      title: {
        display: yAxisTitle ? true : false,
        text: yAxisTitle,
      },
      ticks: {
        callback: function(value, index, ticks) {
          let tickValue = value;
          if (yAxisTickExp) {
            try {
              tickValue = eval(yAxisTickExp);
            } catch (e) {
              console.error('tick callback eval error: ', e.name, e.message);
            }
          }
          return tickValue;
        }
      }
    };

    // Create chart datasets from series.
    updateSeriesFromInput();
    const datasets = [];
    for (let i = 0; i < dataSeries.length; i++) {
      const series = dataSeries[i];
      series.lastValue = null;
      datasets.push({
        label: series.name,
        data: series.data,
        fill: false,
        borderColor: seriesPalette[i % seriesPalette.length],
        tension: 0.1,
        pointStyle: showPoints ? 'circle' : false,
      });
    }
    // Update chart datasets.
    chart.data.datasets = datasets;
    chart.update();

    // Start the periodic task.
    intervalMilliseconds = document.getElementById('input_interval').value
    if (!intervalMilliseconds || intervalMilliseconds < 200) {
      intervalMilliseconds = 200;
    }
    startTimestamp = getTimestamp();
    intervalHandle = setInterval(timerHandler, intervalMilliseconds)

    document.getElementById('start_button').disabled = true;
    document.getElementById('stop_button').disabled = false;

    saveToLocalStorage();
  }

  // Stops drawing the chart.
  function stop() {
    clearInterval(intervalHandle);
    intervalHandle = null;
    document.getElementById('start_button').disabled = false;
    document.getElementById('stop_button').disabled = true;
  }

  // Clears the chart area and series data.
  function clearChart() {
    dataSeries.forEach((series) => {
      series.data = [];
    });
    chart.data.labels = [];
    chart.update();
  }

  // Retrieves stdout from the given command.
  async function getCommandStdout(cmd) {
    const baseURL = pageUrl + '/charts.cgi';
    const url = baseURL + '?cmd=' + encodeURIComponent(cmd);

    let stdoutLines = []
    try {
      const response = await fetch(url, { method: 'GET' });
      if (response.ok) {
        const json = await response.json();
        stdoutLines = json['stdoutLines']
      } else {
        console.error('Invalid response: ', response.status, response.body);
      }
    } catch (e) {
      console.error('Error: ', e.name, e.message);
    }

    return stdoutLines;
  }

  async function timerHandler() {
    const command = document.getElementById('input_command').value
    const stdoutLines = await getCommandStdout(command);
    if (!Array.isArray(stdoutLines) || !stdoutLines.length) {
      console.warn('timerHandler: empty stdout');
      return;
    }

    // Do output processing for each series.
    for (const series of dataSeries) {
      // Perform grep.
      let grepLine;
      for (const line of stdoutLines) {
        if (!series.grep || line.includes(series.grep)) {
          grepLine = line;
          break;
        }
      }

      // Perform RegExp matching.
      let value;
      if (grepLine) {
        const re = new RegExp(series.regExp, 'i');
        const matches = grepLine.match(re);
        if (matches && series.matchGroup < matches.length) {
          // Parse into a number.
          value = Number(matches[series.matchGroup]);
        }
      }

      if (!isNaN(value)) {
        if (series.delta) {
          series.data.push(series.lastValue != null ? value - series.lastValue : null);
          series.lastValue = value;
        } else {
          series.data.push(value);
        }
      } else {
        console.warn('timerHandler: invalid parsed value', value);
        series.data.push(null);
      }
    }

    // Finally, add an X series label and update the chart.
    chart.data.labels.push(getTimestamp() - startTimestamp);
    chart.update();
  }
</script>

</body>
</html>
