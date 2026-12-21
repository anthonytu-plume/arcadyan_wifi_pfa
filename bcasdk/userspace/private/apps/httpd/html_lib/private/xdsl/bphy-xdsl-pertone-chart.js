/******************************************************************************
*  Copyright (C) 2019 Broadcom.
*  The term "Broadcom" refers to Broadcom Inc. and/or its subsidiaries.
*  See broadcom-bas-license.txt for terms and conditions.
******************************************************************************/
import { BPhyChart } from "./bphy-chart.js";

class BPhyXdslPerToneChart extends BPhyChart {
    constructor(options) {
        super(options);

        this._options = $.extend({
            // Default options if not set
            aspectRatio: 5,
            legend: {display: true},
            xMin: 0,
            xMax: 100,
            yMin: -120,
            yMax: 0,
            yOutsideMin: -200,
            yOutsideMax: 200,
            viewMode: 0,  // 0:clear write    1:average   2:max hold   3:min hold
            datasetsColors: ["#aacc88", "#ff9900", "#33cc33", "#66ccff", "#0080ff", "#8000ff"],
            mainColor: "#0080ff",
            minColor: "#00ffbf",
            maxColor: "#8000ff",
            dataName: 'power',
            units: 'dBm/Mhz',
            minDataSetHidden: true,
            maxDataSetHidden: true,
        }, options);

        this._datasetLabelsMap = new Map();
        this.updateOngoing = false;
        this._template.innerHTML += `
            <div class="bphyXdslPerToneChart"></div>
        `;

        // Create shadow dom
        this.attachShadow({ mode: 'open' });
    }

    connectedCallback() {
        // Chart.js Firefox problem:
        // something is wrong with the canvas' 2d context
        // so need to make sure canvas element is attached to shadowRoot
        // prior Chart instantiation
        let clone = this._template.content.cloneNode(true);
        this.shadowRoot.appendChild(clone);

        let container = this.shadowRoot.querySelector('.bphyXdslPerToneChart');
        let canvas = document.createElement("canvas");
        container.appendChild(canvas);
        let context = canvas.getContext('2d');

        this.chartOptions = {
            maintainAspectRatio: true,
            aspectRatio: this._options.aspectRatio,
            title: {
                display: true,
                text: this._options.dataName
            },
            legend: {
                display: this._options.legend.display
            },
            scales: {
                xAxes: [{
                    display: true,
                    type: 'linear',
                    position: 'bottom',
                    ticks: {
                        min: this._options.xMin,
                        max: this._options.xMax
                    },
                    scaleLabel: {
                        display: true,
                        labelString: ((this._options.xunits != null) ? this._options.xunits : 'MHz')
                    }
                }],
                yAxes: [{
                    display: true,
                    ticks: {
                        min: this._options.yMin,
                        max: this._options.yMax
                    },
                    scaleLabel: {
                        display: true,
                        labelString: this._options.units
                    }
                }]
            },
            tooltips: {
                intersect: false
            },
            animation: {
                duration: 0
            },
            annotation: {
                annotations: [
                ]
            },
            plugins: {
                zoom: {
                    pan: {
                        enabled: true,
                        mode: 'xy'
                    },
                    zoom: {
                        enabled: true,
                        wheel: true,
                        mode: 'y',
                        rangeMin: {
                            y: this._options.yOutsideMin
                        },
                        rangeMax: {
                            y: this._options.yOutsideMax
                        },
                        speed: 0.1
                    }
                }
            }
        };

        if (this._options.legendOnClick != null) {
            this.chartOptions.legend.onClick = this._options.legendOnClick;
        }

        this._spectrumAnalyzer = Chart.Line(context, {
            data: {
                datasets: [
                ],
            },
            options: this.chartOptions
        });
    }

    /**
     * TODO
     * Keeping track of Y axis min max boundary
     * whenever a new data set being added/updated
     * */
    updateChartYAxisMinMax(newDataset, newDatasetIdx) {
        var yMin = this._spectrumAnalyzer.options.scales.yAxes[0].ticks.min;
        var yMax = this._spectrumAnalyzer.options.scales.yAxes[0].ticks.max;

        // for now doing fixed Y axis range
        yMin = this.chartOptions.scales.yAxes[0].ticks.min;
        yMax = this.chartOptions.scales.yAxes[0].ticks.max;

        /*
        if ((newDataset == null) || (newDatasetIdx == null)) {
            yMin = this.chartOptions.scales.yAxes[0].ticks.min;
            yMax = this.chartOptions.scales.yAxes[0].ticks.max;
        }
        else {
            for (let i = 0; i < newDataset.length; i++) {
            }
        }
        */

        this._spectrumAnalyzer.options.scales.yAxes[0].ticks.min = yMin;
        this._spectrumAnalyzer.options.scales.yAxes[0].ticks.max = yMax;
    }

    /**
     * update either 'refreshes' the dataset with the existing datasetLabel, or adds a new dataset if datasetLabel wasn't not found in the map.
     * @param {any} params
     * @param {any} dataOnly
     */
    update(params, dataOnly = false) {
        if (this.updateOngoing) {
            console.log('skip update of ' + this._options.dataName + ', still busy')
            return false;
        }

        let datasetLabel = (params.datasetLabel != null) ? params.datasetLabel : this._options.dataName

        this.updateOngoing = true;
        if (!dataOnly) {
            this._spectrumAnalyzer.options.scales.xAxes[0].ticks.min = params.startFrequency;
            this._spectrumAnalyzer.options.scales.xAxes[0].ticks.max = params.stopFrequency;
        }
        var dataToPlot = [];
        // clear write
        dataToPlot = params.data;
        let currentDataset = null;
        if (this._datasetLabelsMap.has(datasetLabel)) {
            currentDataset = this._datasetLabelsMap.get(datasetLabel);
        }
        if (currentDataset != null) {
            currentDataset.data = dataToPlot;
            console.log(`dataset ${datasetLabel} (map size = ${this._datasetLabelsMap.size}), #datasets in analyzer=${this._spectrumAnalyzer.data.datasets.length}`);
        }
        else {
            let datasetsColorsIdx = (this._spectrumAnalyzer.data.datasets.length < this._options.datasetsColors.length)
                ? this._spectrumAnalyzer.data.datasets.length : this._options.datasetsColors.length - 1;

            currentDataset = {
                label: datasetLabel,
                fill: false,
                hidden: false,
                lineTension: 0.1,
                backgroundColor: this._options.datasetsColors[datasetsColorsIdx],
                borderColor: this._options.datasetsColors[datasetsColorsIdx],
                borderCapStyle: 'butt',
                borderDash: [],
                borderDashOffset: 0.0,
                borderJoinStyle: 'miter',
                borderWidth: 0.5,
                pointBorderColor: this._options.datasetsColors[datasetsColorsIdx],
                pointBackgroundColor: this._options.datasetsColors[datasetsColorsIdx],
                pointBorderWidth: 1,
                pointHoverRadius: 2,
                pointHoverBackgroundColor: this._options.datasetsColors[datasetsColorsIdx],
                pointHoverBorderColor: this._options.datasetsColors[datasetsColorsIdx],
                pointHoverBorderWidth: 2,
                pointRadius: 0,
                pointHitRadius: 2,
                data: dataToPlot
            };
            this._spectrumAnalyzer.data.datasets.push(currentDataset);
            this._datasetLabelsMap.set(datasetLabel, this._spectrumAnalyzer.data.datasets[this._spectrumAnalyzer.data.datasets.length - 1]);
            console.log(`New dataset ${datasetLabel} added (map size = ${this._datasetLabelsMap.size}), #datasets in analyzer=${this._spectrumAnalyzer.data.datasets.length}`);
        }

        this.updateChartYAxisMinMax();

        this._spectrumAnalyzer.update({
            duration: 0 // disable animation
        });
        this.updateOngoing = false;
        return true;
    }

    updateFrequency(startFrequency, stopFrequency) {
        console.log('updateFrequency for ' + this._options.dataName + ' ' + startFrequency + '-' + stopFrequency)
        this._spectrumAnalyzer.options.scales.xAxes[0].ticks.min = startFrequency;
        this._spectrumAnalyzer.options.scales.xAxes[0].ticks.max = stopFrequency;
        this._spectrumAnalyzer.update();
    }

    updateViewMode(mode) {
        this._options.viewMode = mode;
    }

    // reset the data points sum/count/max/min
    reset() {
        //console.log("reset called");
        this.clearAllData();
    }

    // remove all populated data from chart, refresh the whole chart line
    clearAllData() {
        this._spectrumAnalyzer.data.labels.splice(0);

        this._datasetLabelsMap.clear();
        //while (this._spectrumAnalyzer.data.datasets.length > 2)
        while (this._spectrumAnalyzer.data.datasets.length > 0)
            this._spectrumAnalyzer.data.datasets.pop();
        // this._spectrumAnalyzer.update();
    }

    highlightFrequencyBands(frequencies, color) {
        if (frequencies.length) {
            frequencies.forEach(freq => {
                var annoation = {
                    drawTime: 'beforeDatasetsDraw',
                    type: 'box',
                    xScaleID: 'x-axis-0',
                    yScaleID: 'y-axis-0',
                    xMin: freq[0].toString(),
                    xMax: freq[1].toString(),
                    backgroundColor: color,
                    borderColor: 'rgba(0,0,0,0)'
                };
                this._spectrumAnalyzer.options.annotation.annotations.push(annoation);
            });

            this._spectrumAnalyzer.update();
        }
    }

    clearHighlightBands() {
        var annoations = this._spectrumAnalyzer.options.annotation.annotations;
        annoations.length = 0;
        this._spectrumAnalyzer.update();
    }

    enableHighlightBandsLegend() {
        this._spectrumAnalyzer.options.scales.xAxes[0].scaleLabel.display = false;

        var legendTemplate = document.createElement("template");
        legendTemplate.innerHTML = `
            <div id="highlight-band-legend" class="row align-items-start">
                <div class="text-center col-md-10 small">Mhz</div>
                <div class="col-md-2">
                    <ul class="d-flex d-inline-flex">
                        <li class="d-flex d-inline-flex mr-2">
                            <span style="background-color:#EECBA3;font-size:12px">FM Radio</span>
                        </li>
                        <li class="d-flex d-inline-flex">
                            <span style="background-color:#EFDBFF;font-size:12px">LTE</span>
                        </li>
                    </ul>
                </div>
            </div>
        `;

        this.shadowRoot.appendChild(legendTemplate.content.cloneNode(true));
        this._spectrumAnalyzer.update();
    }

}

// Register element so it can be declared in html
customElements.define('bphy-xdsl-pertone-chart', BPhyXdslPerToneChart);

// Export the class so it can be imported by js.
export default BPhyXdslPerToneChart;
