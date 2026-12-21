/**
 * Not a stand-alone widget
 * This is used by tabbed line status dashboard
 */
import * as VT from './vertical-table.js';
import BPhyChart from './bphy-xdsl-pertone-chart.js';
//import { MultiqueryManager } from './lib/multi-dataquery-manager.js';
import * as ToneCommon from './tone-data-processing-common.js';

const EchoIRFeetPerSample = (function () {
    let fps = 0;
    const fs = 35.328e6;
    const SPEED = 2e8; // Propagation speed on line
    const FEET_PER_METER = 3.28084;
    const metersPerSample = SPEED / fs / 2; // Pulse must travel there and back, hence div 2
    fps = metersPerSample * FEET_PER_METER;
    //console.log(`calculated EchoIRFeetPerSample = ${fps}`);
    return fps;
})();

const EchoIRXAxisOffset = ((-16) * EchoIRFeetPerSample);

const LI_INFOFIELD_IDS = {
    TYPE: 0
    , DIST: 1
    , REASON: 2
    , LIKELYHOOD: 3
    , IDSMAX: 4
};

export class DiagnosticsTabImpairments {
    constructor(parent) {
        this.parent = parent;

        //this.queryManager = new MultiqueryManager(this);
        //this.queryManager.add({
        //    query: "xdsl/lines?include=number+testParameters/dir/ds/lpSeltResults"
        //    , blocking: true
        //    , procResult: this.processToneData.bind(this, this.queryManager.getQueryCount(), "lpSeltResults")
        //    , procFail: (reason) => { alert(reason); }
        //});

        this.tabid = null;

        this.jHTMLLineContent = null;
        this.jHTMLTCLView = null;
        this.jHTMLLineContentContainers = [];
        this.jHTMLTCLContentContainers = [];

        this.distUnits = "feet";
    }

    getQueryDevice() {
        return this.parent.device;
    }

    addLineContent() {
        this.jHTMLLineContentContainers.push({});
        let newTablesContainer = this.jHTMLLineContentContainers[this.jHTMLLineContentContainers.length - 1];
        let lineContainerId = "lineimpairmentstables" + this.jHTMLLineContentContainers.length;
        newTablesContainer.jHTMLLineTables = $(
`
<div class="col-sm-6" id="${lineContainerId}">
    <div id="lpseltdatamissing" class="card">
        <div class="card-body"><h6>No LP-SELT data available</h6></div>
    </div>
	<div id="lpseltirview" class="card">
		<div class="card-body">
            <h5 class="card-title"></h5>
            <div class="container">
                <div class="row mb-2">
                    <div class="p-0 table-responsive">
                        <table class='table-bordered table-sm'>
                            <tbody>
                                <tr>
                                    <th style="vertical-align: top; text-align: center;">Fault Type</th>
                                    <th style="vertical-align: top; text-align: center;">Distance <span id="lifdistlbl">(${this.distUnits})</span></th>
                                    <th style="vertical-align: top; text-align: center;">Reason</th>
                                    <th style="vertical-align: top; text-align: center;">Likelyhood</th>
                                </tr>
                                <tr>
                                    <td id="liftypeval" style="text-align: center">None detected</td>
                                    <td id="lifdistval" style="text-align: center">-</td>
                                    <td id="lifreaval" style="text-align: center">-</td>
                                    <td id="liflikeval" style="text-align: center">-</td>
                                </tr>
                            </tbody>
                        </table>
                    </div>
                </div>
                <div class="row">
                    <div id="liechoir-table" class="col-sm-12 card"></div>
                </div>
            </div>
		</div>
	</div>
</div>
`
        );
        this.jHTMLLineContent.append(newTablesContainer.jHTMLLineTables);

        newTablesContainer.jHTMLLineLabel = newTablesContainer.jHTMLLineTables.find(".card-title").eq(0);

        newTablesContainer.jHTMLLineLPSELTIRViewContainers = [];
        newTablesContainer.jHTMLLineLPSELTIRViewContainers.push(newTablesContainer.jHTMLLineTables.find("#lpseltdatamissing").eq(0));
        newTablesContainer.jHTMLLineLPSELTIRViewContainers.push(newTablesContainer.jHTMLLineTables.find("#lpseltirview").eq(0));
        newTablesContainer.jHTMLLineLPSELTIRViewContainers[0].show();
        newTablesContainer.jHTMLLineLPSELTIRViewContainers[1].hide();
        
        newTablesContainer.jHTMLLineLPSELTIRInfoFields = new Array(LI_INFOFIELD_IDS.IDSMAX);
        newTablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.TYPE] = newTablesContainer.jHTMLLineTables.find("#liftypeval").eq(0);
        newTablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.DIST] = newTablesContainer.jHTMLLineTables.find("#lifdistval").eq(0);
        newTablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.REASON] = newTablesContainer.jHTMLLineTables.find("#lifreaval").eq(0);
        newTablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.LIKELYHOOD] = newTablesContainer.jHTMLLineTables.find("#liflikeval").eq(0);

        newTablesContainer.jHTMLLineLPSELTIRInfoDistLbl = newTablesContainer.jHTMLLineTables.find("#lifdistlbl").eq(0);

        newTablesContainer.jHTMLLineLPSELTIRChart = newTablesContainer.jHTMLLineTables.find("#liechoir-table").eq(0);
        newTablesContainer.phyDiagnosticsChart = new BPhyChart({
            simulation: false
            , aspectRatio: (4 / 3)
            , legend: { display: false }
            , xMin: EchoIRXAxisOffset
            , xMax: 106
            , yMin: -200
            , yMax: 200
            , yOutsideMin: 'original'
            , yOutsideMax: 'original'
            , datasetsColors: ["#0349fc"]
            , dataName: 'Echo Impulse Response'
            , units: 'Amplitude'
            , xunits: 'feet'
        });
        newTablesContainer
            .jHTMLLineLPSELTIRChart.get(0)
            .appendChild(newTablesContainer.phyDiagnosticsChart);
    }

    addTCLView() {
        this.jHTMLTCLContentContainers.push({});
        let newTablesContainer = this.jHTMLTCLContentContainers[this.jHTMLTCLContentContainers.length - 1];
        let containerId = "linetclviewtables" + this.jHTMLTCLContentContainers.length;
        newTablesContainer.jHTMLLineTables = $(
            `
<div class="col-sm-6" id="${containerId}">
    <div id="lpseltdatamissing" class="card">
        <div class="card-body"><h6>No LP-SELT data available</h6></div>
    </div>
	<div id="lpselttclview" class="card">
		<div class="card-body">
            <h5 class="card-title"></h5>
            <div class="container">
                <div class="row mb-2">
                    <div id="litclinfo-table" class="card"></div>
                </div>
                <div class="row">
                    <div id="litclpt-table" class="col-sm-12 card"></div>
                </div>
            </div>
		</div>
	</div>
</div>
`
        );
        this.jHTMLTCLView.append(newTablesContainer.jHTMLLineTables);

        newTablesContainer.jHTMLTCLViewContainers = [];
        newTablesContainer.jHTMLTCLViewContainers.push(newTablesContainer.jHTMLLineTables.find("#lpseltdatamissing").eq(0));
        newTablesContainer.jHTMLTCLViewContainers.push(newTablesContainer.jHTMLLineTables.find("#lpselttclview").eq(0));
        newTablesContainer.jHTMLTCLViewContainers[0].show();
        newTablesContainer.jHTMLTCLViewContainers[1].hide();

        newTablesContainer.jHTMTCLInfoTable = newTablesContainer.jHTMLLineTables.find("#litclinfo-table").eq(0);
        newTablesContainer.jHTMLTCLPerToneChart = newTablesContainer.jHTMLLineTables.find("#litclpt-table").eq(0);

        // Avg. TCL Info Table
        newTablesContainer.phyDiagnosticsAvgTCLInfoTable = new VT.default(newTablesContainer.jHTMTCLInfoTable
            , {
                "Average Line Balance (TCL, dB)": (val) => { return `${val}`; }
            }
            , -1, /[ \/\(\)\,]/g);
        newTablesContainer.phyDiagnosticsAvgTCLInfoTable.addColumn(1);

        newTablesContainer.phyDiagnosticsChart = new BPhyChart({
            simulation: false
            , aspectRatio: (4 / 3)
            , legend: { display: false }
            , xMin: 0
            , xMax: 106
            , yMin: -80
            , yMax: 1
            , yOutsideMin: 'original'
            , yOutsideMax: 'original'
            , datasetsColors: ["#0349fc"]
            , dataName: 'Line Balance (TCL)'
            , units: 'dB'
        });
        newTablesContainer
            .jHTMLTCLPerToneChart.get(0)
            .appendChild(newTablesContainer.phyDiagnosticsChart);
    }

    removeLastLineContent() {
        if (this.jHTMLLineContentContainers.length == 0)
            return;
        let idx = this.jHTMLLineContentContainers.length - 1;
        let jhtmlel = this.jHTMLLineContentContainers[idx].jHTMLLineTables;
        jhtmlel.remove();
        this.jHTMLLineContentContainers.splice(idx, 1);
    }

    render(tabid) {
        let self = this;
        this.tabid = tabid;

        let jHTMLTabContent = $(`#${this.tabid} div#bphy-xdsl-diagli-tables`);
        this.jHTMLLineContent = $(`<div class="row mb-2"></div>`);
        jHTMLTabContent.append(this.jHTMLLineContent);

        this.jHTMLTCLView = $(`<div class="row mb-2"></div>`);
        jHTMLTabContent.append(this.jHTMLTCLView);

        if (this.parent.jBtnDistUnits != null) {
            this.parent.jBtnDistUnits.text(this.distUnits);
            this.parent.jBtnDistUnits.off('click');
            this.parent.jBtnDistUnits.on('click', function () {
                self.toggleDistanceUnits();
            });
        }
    }

    update() {
		console.log("DiagnosticsTabImpairments.update called");
        // Line Selector Wrapper is hardcoded to set lineSel for "showtime" lines only
        // overriding this for "Summary" and for "PerTone" tabs so that lineSel lists all selected lines
        //this.parent.lineSelection.recalcQueryLineSel(false);
        //let lineSel = this.parent.lineSelection.getSelectedLinesQueryLineSel(false);
        //if (lineSel === "")
        //    return false;
        //this.queryManager.setLineSel(lineSel);
        //this.queryManager.runQuery(0);
		this.parent.requestToneData({
			requestUri: '/xdsljsondata.cmd'
			, procResult: this.processToneData.bind(this, 0, "lpSeltResults")
			, procFail: (reason) => { alert(reason); }
		});
        return true;
    }

    magnitudeCplx(d) {
        let mag = [];
        d.forEach(cplxval => {
            let val = (cplxval.x ** 2 + cplxval.y ** 2);
            mag.push((val!=0)?Math.log10(val) * 10:0);
        });
        return mag;
    }

    processToneData(qIdx, toneType, queryRes) {
        console.log("DiagnosticsTabImpairments.processToneData called qIdx="+qIdx);
        //console.log(queryRes);

        //this.queryManager.runQueryAfter(qIdx, true);

        let selectedLineIds = [0, 1]; //this.parent.lineSelection.getSelectedLines();
        //console.log(selectedLineIds);
        while (selectedLineIds.length > this.jHTMLLineContentContainers.length)
            this.addLineContent();
        while (selectedLineIds.length < this.jHTMLLineContentContainers.length)
            this.removeLastLineContent();

        if (this.jHTMLTCLContentContainers.length == 0) { // at the moment, only one TCL info container is required
            this.addTCLView();
        }

        let lines = queryRes["data"]["lines"];
        if (lines.length > this.jHTMLLineContentContainers.length) {
            console.log("error: unexpected number of returned lines");

            this.jHTMLLineContentContainers.forEach(c => {
                c.jHTMLLineLPSELTIRViewContainers[0].show();
                c.jHTMLLineLPSELTIRViewContainers[1].hide();
            });
            this.jHTMLTCLContentContainers.forEach(c => {
                c.jHTMLTCLViewContainers[0].show();
                c.jHTMLTCLViewContainers[1].hide();
            });
            return;
        }

        let isTclViewUpdated = false;

        const distUnitsCoeff = (this.distUnits === "feet") ? 1 : (1 / 3.28084);

        for (let li = 0; li < lines.length; li++) {
            let line = lines[li];
            let lineNumber = line["number"];

            //if (!this.parent.lineSelection.hasSelectedLineId(lineNumber))
            //    continue;

            let tablesContainer = this.jHTMLLineContentContainers[li];

            const linelbl = "Line " + lineNumber;
            tablesContainer.jHTMLLineLabel.html(linelbl);

            if ((line["testParameters"] == null)
                || (line["testParameters"]["dir"] == null)
                || (line["testParameters"]["dir"]["ds"] == null)
                || (line["testParameters"]["dir"]["ds"][toneType] == null)) {
                console.log("DiagnosticsTabImpairments.processToneData: warning: LP-SELT result not available");
                tablesContainer.jHTMLLineLPSELTIRViewContainers[0].show();
                tablesContainer.jHTMLLineLPSELTIRViewContainers[1].hide();
                continue;
            }
            tablesContainer.jHTMLLineLPSELTIRViewContainers[0].hide();
            tablesContainer.jHTMLLineLPSELTIRViewContainers[1].show();

            let lpSeltResults = line["testParameters"]["dir"]["ds"][toneType];

            ///////////////////////////
            // updating info table
            if (lpSeltResults["impairment"] == true) {
                if (lpSeltResults["shuntFault"] == true) {
                    tablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.TYPE].html("Shunt");
                    if (lpSeltResults["openShort"] == true) {
                        tablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.REASON].html("short circuit");
                        tablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.LIKELYHOOD].html("likely");
                    }
                    else {
                        tablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.REASON].html("bridge tap");
                        tablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.LIKELYHOOD].html("likely");
                    }
                }
                else {
                    tablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.TYPE].html("Series");
                    if (lpSeltResults["openShort"] == true) {
                        tablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.REASON].html("open circuit");
                        tablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.LIKELYHOOD].html("likely");
                    }
                    else {
                        tablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.REASON].html("-");
                        tablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.LIKELYHOOD].html("-");
                    }
                }

                let dist = distUnitsCoeff * lpSeltResults["distFt"];
                if (this.distUnits != "feet")
                    dist = dist.toFixed(2); // only for meters want to have this formatting, note, after this point dist is a string
                tablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.DIST].html(dist);
                tablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.DIST].get(0).distFt = lpSeltResults["distFt"]; // saving distFt in DOM element

            }
            else {
                tablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.TYPE].html("None detected");
                tablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.DIST].html("-");
                tablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.DIST].get(0).distFt = 0; // clearing distFt in DOM element just in case
                tablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.REASON].html("-");
                tablesContainer.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.LIKELYHOOD].html("-");
            }

            ///////////////////////////////////////////////////////
            // updating pertone charts
            
            // clearing all the charts for the current line
            const  chart = this.jHTMLLineContentContainers[li].phyDiagnosticsChart;
            chart.reset();

            ///////////////////////////////////////////////////////
            // echoIR chart
            if (lpSeltResults["echoIR"] == null) {
                $(chart).hide();
            }
            else {
                $(chart).show();

                let toneData = lpSeltResults["echoIR"];
                console.log("echoIR.dataB64: len=" + toneData["dataB64"].length);
                let dataRef = ToneCommon._unmapDataFromBase64(
                    toneData["dataB64"]
                    , toneData["metadata"]["offset"]
                    , toneData["metadata"]["scale"]
                    , toneData["metadata"]["size"]
                    , toneData["metadata"]["size"] != 1
                );
                console.log("dataRef = " + dataRef);
                const dataRange = [toneData["range"]["start"], toneData["range"]["stop"]];
                const interval = (toneData["range"]["increment"] != null) ? toneData["range"]["increment"] : 1;
                const floorVal = 0;
                dataRef = ToneCommon.normalizeData(dataRef, dataRange, interval, floorVal);
                console.log("echoIR dataRef.length=" + dataRef.length);
                let dataPoints = [];
                const scaling = 2 ** 14;
                const distPerSample = distUnitsCoeff * EchoIRFeetPerSample;
                for (let i = 0; i < dataRef.length; i++) {
                    dataRef[i] /= scaling;
                    dataPoints.push({ x: ((i - 16) * distPerSample), y: dataRef[i] });
                }

                let params = {
                    datasetLabel: "echoIR"
                    , startFrequency: (distUnitsCoeff * EchoIRXAxisOffset)
                    , stopFrequency: ((dataRef.length * distPerSample) + (distUnitsCoeff * EchoIRXAxisOffset))
                    , data: dataPoints
                }

                ////////////////
                // chart rescaling - note, not modifying tablesContainer.phyDiagnosticsCharts[1]._spectrumAnalyzer directly
                // reason being tablesContainer.phyDiagnosticsCharts[1].update() calls updateChartYAxisMinMax() 
                // which reads these and applies them to _spectrumAnalyzer
                let [ymin, ymax] = ToneCommon.findDataMinMax(dataRef, [0, dataRef.length - 1], [[0, dataRef.length - 1]]);
                chart.chartOptions.scales.yAxes[0].ticks.min = ymin;
                chart.chartOptions.scales.yAxes[0].ticks.max = ymax;

                // setting X-axis label in case it was changed
                chart._spectrumAnalyzer.options.scales.xAxes[0].scaleLabel.labelString = this.distUnits;

                if (!chart.update(params, false)) {
                    console.log("DiagnosticsTabImpairments.processToneData: error: failed to update echoIR chart");
                }
            } // if (lpSeltResults["echoIR"] == null) {

            ///////////////////////////////////////////////////////
            // echoCmIR chart
            if (lineNumber == 0) {// !!! at the moment expecting TCL data on Line 0 only !!!
                
                this.jHTMLTCLContentContainers[0].jHTMLTCLViewContainers[0].hide();
                this.jHTMLTCLContentContainers[0].jHTMLTCLViewContainers[1].show();

                const tclchart = this.jHTMLTCLContentContainers[0].phyDiagnosticsChart; // at the moment, there is only one TCL info container at idx 0
                tclchart.reset();

                this.jHTMLTCLContentContainers[0]
                    .phyDiagnosticsAvgTCLInfoTable
                    .updateColumnByPos(1, { "Average Line Balance (TCL, dB)": lpSeltResults["tclDB"]});

                if (lpSeltResults["echoCmIR"] == null) {
                    $(tclchart).hide();
                }
                else {
                    $(tclchart).show();
                    
                    const toneResolution = 4312.5;  // LP-SELT always run in 17a mode
                    let toneData = lpSeltResults["echoCmIR"];
                    console.log("echoCmIR.dataB64: len=" + toneData["dataB64"].length);
                    let dataRef = ToneCommon._unmapDataFromBase64(
                        toneData["dataB64"]
                        , toneData["metadata"]["offset"]
                        , toneData["metadata"]["scale"]
                        , toneData["metadata"]["size"]
                        , toneData["metadata"]["size"] != 1
                    );
                    const dataRange = [toneData["range"]["start"], toneData["range"]["stop"]];
                    const interval = (toneData["range"]["increment"] != null) ? toneData["range"]["increment"] : 1;
                    const floorVal = 0;
                    dataRef = ToneCommon.normalizeData(dataRef, dataRange, interval, floorVal);
                    console.log("echoCmIR dataRef.length=" + dataRef.length);
                    let tofill = 8192 - dataRef.length;
                    while ((tofill--) > 0)
                        dataRef.push(0);
                    dataRef.splice(8192);
                    console.log("echoCmIR dataRef.length=" + dataRef.length);
                    let fft = ToneCommon.FFT(dataRef, dataRef.length);
                    fft.splice(4096);
                    const scaling = 2 ** 14;
                    for (let i = 0; i < fft.length; i++) {
                        fft[i].x /= scaling;
                        fft[i].y /= scaling;
                    }
                    let data = this.magnitudeCplx(fft);
                    //console.log(data);
                    //console.log("data.length=" + data.length);

                    let dataPoints = [];
                    let toneIndex = 0;
                    data.forEach(value => {
                        dataPoints.push({ x: (toneIndex * toneResolution / 1e6), y: value });
                        toneIndex++;
                    });
                    let params = {
                        datasetLabel: "echoCmIR"
                        , startFrequency: 0
                        , stopFrequency: (toneIndex * toneResolution / 1e6)
                        , data: dataPoints
                    }
                    //console.log(params);

                    ////////////////
                    // chart rescaling - note, not modifying tablesContainer.phyDiagnosticsCharts[1]._spectrumAnalyzer directly
                    // reason being tablesContainer.phyDiagnosticsCharts[1].update() calls updateChartYAxisMinMax() 
                    // which reads these and applies them to _spectrumAnalyzer
                    /*
                    let [ymin, ymax] = ToneCommon.findDataMinMax(data, [0, data.length - 1], [[0, data.length - 1]]);
                    tablesContainer.phyDiagnosticsCharts[1].chartOptions.scales.yAxes[0].ticks.min = ymin;
                    tablesContainer.phyDiagnosticsCharts[1].chartOptions.scales.yAxes[0].ticks.max = ymax;
                    */
                    if (!tclchart.update(params, false)) {
                        console.log("DiagnosticsTabImpairments.processToneData: error: failed to update echoCmIR chart");
                    }

                    isTclViewUpdated = true;
                } // if (lpSeltResults["echoIR"] == null) {
            } // if (lineNumber == 0) {

        } // for (let li = 0; li < lines.length; li++) {

        if (!isTclViewUpdated) {
            this.jHTMLTCLContentContainers.forEach(c => {
                c.jHTMLTCLViewContainers[0].show();
                c.jHTMLTCLViewContainers[1].hide();
            });
        }
    }

    toggleDistanceUnits() {

        if (this.distUnits === "feet") {
            this.distUnits = "meters";
        }
        else {
            this.distUnits = "feet";
        }

        this.parent.jBtnDistUnits.text(this.distUnits);

        this.jHTMLLineContentContainers.forEach(c => {
            const chart = c.phyDiagnosticsChart;
            // toggling lables in info table and in a chart
            c.jHTMLLineLPSELTIRInfoDistLbl.html(`(${this.distUnits})`);
            chart._spectrumAnalyzer.options.scales.xAxes[0].scaleLabel.labelString = this.distUnits;

            // updating info table value
            let dist = c.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.DIST].get(0).distFt;
            if (this.distUnits != "feet")
                dist = (dist / 3.28084).toFixed(2); // only when we do division use formatting, after this point dist is a string
            console.log("new dist=" + dist);
            c.jHTMLLineLPSELTIRInfoFields[LI_INFOFIELD_IDS.DIST].html(dist);

            // updating the chart
            // NOTE: we are expecting the char to have only SINGLE set of data which we going to rescale to reflect the new distance unit
            let dataInChart = chart._spectrumAnalyzer.data.datasets[0].data;
            const coeff = (this.distUnits === "feet") ? 3.28084 : (1 / 3.28084);
            if ((dataInChart != null) && (dataInChart.length > 0)) {
                dataInChart.forEach(sample => {
                    sample.x *= coeff;
                });

                let params = {
                    datasetLabel: "echoIR"
                    , startFrequency: dataInChart[0].x
                    , stopFrequency: dataInChart[dataInChart.length - 1].x
                    , data: dataInChart
                }
                chart.update(params, false)
            }
            else {
                // just do refresh on everything just in case
                console.log("DiagnosticsTabImpairments.toggleDistanceUnits: warning: missing data in the echoIR chart...need to run refresh");
            }
        });
    }
}
