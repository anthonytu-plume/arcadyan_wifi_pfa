// very basic vertical table, probably will expand it (e.g. add paging)

import { isArray } from './tone-data-processing-common.js';

export default class VerticalTable {
    constructor(container, fields, indexFieldId, keyNormalizationRule) {
        if (keyNormalizationRule != null) {
            this.keyNormalizationRule = keyNormalizationRule;
        }
        else {
            this.keyNormalizationRule = / /g;
        }

        $(container).html(
            `<div class='table-responsive'>
                <table class='table-bordered table-sm'>
                    <tbody id='vert-table-rows'>
                    </tbody>
                </table>
            </div>`
        );

        let found = $(container).find("tbody#vert-table-rows");
        if (found.length > 0) {
            this.jqTableOfRows = found.eq(0);
        }
        else {
            console.log("Should never ever be here");
            this.jqTableOfRows = {};
        }
        //console.log("found vert tbodies " + $(container).find("tbody#vert-table-rows").length);

        this.rowIds = [];
        this.rowValueHandlers = [];
        this.mapRowIds = new Map();
        this.rowCount = 0;
        this.colCount = 0;
        this.indexFieldId = -1;
                
        let blankRowCounter = 0;

        Object.entries(fields).forEach(
            ([key, value]) => {
                let keyId = key.replace(this.keyNormalizationRule, "_");

                if ((keyId === "") || (keyId.substring(0, "blank".length) === "blank")) {
                    //console.log(keyId);
                    keyId = "blank" + blankRowCounter;
                    key = "";
                    blankRowCounter++;
                }
                
                let rowId = `vt-${keyId}-row`;
                this.jqTableOfRows.append(
                    `<tr class=m-0 id='${rowId}'>
                        <th class='text-left' id='vt-${keyId}-fieldName'>${key}</td>
                    </tr>`
                );

                this.rowIds.push(rowId);
                this.rowValueHandlers.push({ "handler": value });
                this.mapRowIds.set(this.rowIds[this.rowIds.length - 1], (this.rowIds.length - 1));
                this.rowCount++;
            }
        );
        //console.log("rowIds: " + this.rowIds);

        if (this.rowCount > 0) {
            this.colCount = 1; // we initialized the table with header column
        }

        if ((0 <= indexFieldId) && (indexFieldId < this.rowCount)) {
            // we want to index columns using the field specified by indexFieldId
            this.indexFieldId = indexFieldId;
            this.colIndices = {};
            this.colIndices.mapIdxToPos = new Map();
            this.colIndices.posToIdx = [];
            this.colIndices.posToIdx[0] = Object.entries(fields)[this.indexFieldId][0] + "";
            //console.log("Indexed by " + this.colIndices.posToIdx[0]);
            //console.log("this.colIndices.posToIdx[0] = " + this.colIndices.posToIdx[0]);
            this.colIndices.mapIdxToPos.set(this.colIndices.posToIdx[0], 0);
        }

        this.container = container;
    }

    isIndexed() {
        return ((this.indexFieldId >= 0) && (this.indexFieldId < this.rowCount));
    }

    getIndexForPos(pos) {
        if ((!this.isIndexed()) || (pos < 1) || (pos >= this.colCount)) {
            return null;
        }
        return this.colIndices.posToIdx[pos];
    }

    getPosForIndex(index) {
        if ((!this.isIndexed()) || (!this.colIndices.mapIdxToPos.has(index))) {
            return (-1);
        }
        return this.colIndices.mapIdxToPos.get(index);
    }

    getColIndices() {
        if (!this.isIndexed()) {
            return [];
        }
        // return by value , i.e. copy of posToIdx is returned
        return this.colIndices.posToIdx.slice();
    }

    getRowIndexForFieldName(fn) {
        // assuming we are passing in a field name 
        let keyId = fn.replace(this.keyNormalizationRule, "_");
        let rowId = `vt-${keyId}-row`;
        if (this.mapRowIds.has(rowId)) {
            let rowIndex = this.mapRowIds.get(rowId);
            if ((0 <= rowIndex) && (rowIndex < this.rowCount)) {// just being paranoid
                return rowIndex;
            }
        }
        return (-1);
    }

    // updateColumn
    // all fields should be provided in data set
    // But if we want to skip updating some fields, set 'null' for that field in the data set
    updateColumnByPos(pos, data) {
        let self = this;

        if ((pos < 1) || (this.colCount<=pos) ) {
            console.log("Invalid pos: " + pos);
            return false;
        }

        if (data == null) {
            console.log("data is null");
            return false;
        }

        if (! isArray(data) ) {
            // assuming we passed in an object with specified row ids to update data
            // so just convert it to array
            let newData = [];
            for (let ndi = 0; ndi < this.rowCount; ndi++) {
                newData.push(null);
            }
            Object.entries(data).forEach(
                ([key, value]) => {
                    let rowIndex = this.getRowIndexForFieldName(key);
                    if (rowIndex >= 0) {
                        newData[rowIndex] = value;
                    }
                }
            );

            if ((this.indexFieldId>=0) && (newData[this.indexFieldId] == null)) {
                newData[this.indexFieldId] = this.colIndices.posToIdx[pos];
            }

            data = newData;
        }
        //console.log("updateColumnByPos data: " + data);

        if ((data.length != this.rowCount)) {
            for (let fi = data.length; fi < this.rowCount; fi++) {
                data.push(null);
            }
        }

        let jqRows = this.jqTableOfRows.children();
        if (jqRows.length < 1) {
            console.log("table is not initialized with rows... exiting");
            return false;
        }

        // Warning!!!
        // For indexing check we only make sure that the corresponding field is provided
        // we do not check for index conflict, thus, this allows to overwrite index at current position
        // so we have to update the indexing metadata accordingly
        // To update a column with specific index, use updateColumnByIndex(index)
        let updateIndex = false;
        if (this.isIndexed()) {
            // This table was configured to be indexed. have to make sure the corresponding field is provided
            if (data[this.indexFieldId] == null) {
                console.log("Indexed table requires field '" + this.colIndices.posToIdx[0] + "' to be provided");
                return false;
            }
            // check if we modifying current column's index value
            if (this.getIndexForPos(pos) != data[this.indexFieldId]) {
                if (this.getPosForIndex(data[this.indexFieldId]+"")>0) {
                    // we found that there is already same index exists but at different pos, not good, need a program fix
                    console.log("Error: while at " + pos + " index '" + data[this.indexFieldId] + "' was found at different pos");
                    return false;
                }
                updateIndex = true;
            }
        }

        jqRows.each(function (rowIndex) {
            // Reminder: when table column is updated with values, some of them can be null indicating "no update"
            if (data[rowIndex] != null) {
                //console.log("updating col:" + pos + " row:" + rowIndex + " data:" + data[rowIndex]);
                let newdata = data[rowIndex];
                let dataHandler = self.rowValueHandlers[rowIndex]["handler"];
                if (dataHandler != null) {
                    newdata = dataHandler(newdata);
                }

                let jCell = $(this).children().eq(pos);
                let jCellActionAttr = jCell.attr('cellaction');
                if (jCellActionAttr != null && jCellActionAttr == 'popover') {
                    // not using find since expecting only one child within the cell with popover action (which is <a>)
                    jCell.children().eq(0).html(newdata);
                }
                else {
                    jCell.html(newdata);
                }

                if (updateIndex && (rowIndex == this.indexFieldId)) {
                    console.log("Warning: changing index at pos " + pos);
                    this.colIndices.mapIdxToPos.delete(this.colIndices.posToIdx[pos]);
                    this.colIndices.posToIdx[pos] = data[rowIndex]+"";
                    this.colIndices.mapIdxToPos.set(this.colIndices.posToIdx[pos], pos);
                }
            }
        });

        return true;
    }

    updateColumnByIndex(index, data) {
        if (!this.isIndexed) {
            return (-1);
        }

        let pos = this.getPosForIndex(index + "");
        if ((data != null) && (data[this.indexFieldId] == null)) {
            // if we see that index field was not set, we just set it ourself
            data[this.indexFieldId] = index;
        }
        return this.updateColumnByPos(pos, data);
    }

    addColumn(pos, data, dataCellAction) {
        let self = this;
        // first row is predefined and designated as a "header" column
        if (pos < 1) {
            return (-1);
        }

        if (this.rowCount < 1) {
            console.log("table is not initialized with rows... exiting");
            return (-2);
        }
        let jqRows = this.jqTableOfRows.children();
        if (jqRows.length != this.rowCount) {
            console.log("paranoia mode: something is really broken (rowCount)");
            return (-3);
        }

        if (this.colCount < 1) {
            console.log("table was not initialized properly (no header col)... exiting");
            return (-4);
        }
        let rowlen = jqRows.eq(0).children().length; // checking the very first row to see how many cells(i.e. children) it has
        if (rowlen != this.colCount) {
            console.log("paranoia mode: smoething is really broken (colCount)");
            return (-5);
        }

        let dataRef = data;
        if (dataRef == null) {
            dataRef = [];
        }
        if ((dataRef.length != jqRows.length)) {
            for (let fi = dataRef.length; fi < jqRows.length; fi++) {
                dataRef.push(null);
            }
        }

        let dataCellActionRef = dataCellAction;
        if (dataCellActionRef == null) {
            dataCellActionRef = [];
        }
        if ((dataCellActionRef.length != jqRows.length)) {
            for (let fi = dataCellActionRef.length; fi < jqRows.length; fi++) {
                dataCellActionRef.push(null);
            }
        }

        if (this.isIndexed()) {
            // This table was configured to be indexed. have to make sure the corresponding field is provided
            if (dataRef[this.indexFieldId] == null) {
                console.log("Indexed table requires field '" + this.colIndices.posToIdx[0] + "' to be provided");
                return (-6);
            }
            // check if we already have a column with this index
            if (this.getPosForIndex(dataRef[this.indexFieldId]+"") > 0) {
                console.log("Column with index '" + dataRef[this.indexFieldId] + "' already exists");
                return (-7);
            }
        }

        pos = (pos > rowlen) ? rowlen : pos;
        jqRows.each(function (rowIndex) {
            // Reminder: this is initial value setting, so we want to handle null value
            // but when we update the column with new values using (eg updateColumnByPos() ), null is handled differently
            let curval = (dataRef[rowIndex] != null) ? dataRef[rowIndex] : "";

            let dataHandler = self.rowValueHandlers[rowIndex]["handler"];
            if (dataHandler != null) {
                curval = dataHandler(curval);
            }

            if (dataCellActionRef[rowIndex] != null && dataCellActionRef[rowIndex].popoverConfig != null) {
                $(this).children().eq(pos - 1).after(`<td class='text-right' cellaction='popover'><a href='' onclick='return false;' cellactionwrapper='popover' tabindex='0'>${curval}</a></td>`);
                $(this).children().eq(pos).children().eq(0).popover(dataCellActionRef[rowIndex].popoverConfig);

                if (dataCellActionRef[rowIndex].popoverEventCallbacks != null) {
                    let jA = $(this).children().eq(pos).children().eq(0);

                    if (dataCellActionRef[rowIndex].popoverEventCallbacks.shown!=null)
                        jA.on('shown.bs.popover', dataCellActionRef[rowIndex].popoverEventCallbacks.shown);
                }

                if (dataCellActionRef[rowIndex].attachProperties != null) {
                    let domA = $(this).children().eq(pos).children().eq(0)[0];

                    Object.entries(dataCellActionRef[rowIndex].attachProperties).forEach(
                        ([key, value]) => {
                            if (value!=null)
                                domA[key] = value;
                        }
                    );
                }
            }
            else {
                $(this).children().eq(pos - 1).after(`<td class='text-right'>${curval}</td>`);
            }
        });

        rowlen++;
        // checking the very first row to see how many cells(i.e. children) it has
        // if fully paranoid, need to check all the rows
        if (rowlen != jqRows.eq(0).children().length) {
            console.log("paranoia mode: this isn't good");
            return (-8);
        }

        // at this point we can set "shortcut" metadata about the table , e.g. colCount
        this.colCount = rowlen;
        if (this.isIndexed()) {
            this.colIndices.posToIdx.splice(pos, 0, dataRef[this.indexFieldId] + "");
            // recalculating map
            for (let i = 0; i < this.colIndices.posToIdx.length; i++) {
                this.colIndices.mapIdxToPos.set(this.colIndices.posToIdx[i], i);
            }
            //console.log("addColumn(): current indices: " + this.colIndices.posToIdx);
        }

        return pos;
    }

    removeColumn(pos) {
        
        if (this.rowCount < 1) {
            return (-2);
        }

        let jqRows = this.jqTableOfRows.children();
        if (jqRows.length != this.rowCount) {
            return (-3);
        }

        if (this.colCount < 1) {
            return (-4);
        }

        let rowlen = jqRows.eq(0).children().length; // checking the very first row to see how many cells(i.e. children) it has
        if (rowlen != this.colCount) {
            return (-5);
        }

        if (pos >= rowlen) {
            pos = rowlen - 1;
        }
        if (pos < 1) { // not allowing to remove "header" column
            return (-1);
        }

        jqRows.each(function (rowIndex) {
            $(this).children().eq(pos).remove();
        });

        this.colCount--;
        if (this.isIndexed()) {
            this.colIndices.mapIdxToPos.delete(this.colIndices.posToIdx[pos]);
            this.colIndices.posToIdx.splice(pos, 1);
            // recalculating map
            for (let i = 0; i < this.colIndices.posToIdx.length; i++) {
                this.colIndices.mapIdxToPos.set(this.colIndices.posToIdx[i], i);
            }
        }

        return 0;
    }

    hideRowByFieldname(fieldname) {
        let keyId = fieldname.replace(this.keyNormalizationRule, "_");
        let rowId = `vt-${keyId}-row`;
        if (!this.mapRowIds.has(rowId)) {
            console.log("Error: couldn't find rowId: " + rowId);
            return;
        }
        let rowPos = this.mapRowIds.get(rowId);
        this.jqTableOfRows.children().eq(rowPos).hide();
    }

    showRowByFieldname(fieldname) {
        let keyId = fieldname.replace(this.keyNormalizationRule, "_");
        let rowId = `vt-${keyId}-row`;
        if (!this.mapRowIds.has(rowId)) {
            console.log("Error: couldn't find rowId: " + rowId);
            return;
        }
        let rowPos = this.mapRowIds.get(rowId);
        this.jqTableOfRows.children().eq(rowPos).show();
    }

    getColumnCells(pos) {
        let ret = [];
        if ((pos < 0) || (pos >= this.colCount))
            return ret;

        let jqRows = this.jqTableOfRows.children();
        jqRows.each(function () {
            let jqCell = $(this).children().eq(pos); //not expecting this to fail ever
            if ((jqCell != null) && (jqCell.is("td") || jqCell.is("th")) )
                ret.push(jqCell);
        });
        return ret;
    }
}
