
/*global DashboardPage Bas*/
let Base64 = (function () {

    var ALPHA = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/';
    var Base64 = function () { };

    var _encode = function (value) {

        if (typeof (value) !== 'number') {
            throw 'Value is not number!';
        }

        var result = '', mod;
        var chunkCount = 0;
        do {
            mod = (value >> (6 * chunkCount)) % 64;
            result = ALPHA.charAt(mod) + result;
            chunkCount += 1;
        } while (chunkCount < 4);
        return result;
    };

    var _decode = function (value) {

        var result = 0;
        for (var i = 0, len = value.length; i < len; i++) {
            result *= 64;
            if (value[i] !== '=') {
                result += ALPHA.indexOf(value[i]);
            }
        }

        return result;
    };

    Base64.prototype = {
        constructor: Base64,
        encode: _encode,
        decode: _decode
    };

    return Base64;

})();

let _unmapDataFromBase64 =
    (inString, offset, scale, numBytes, signExt, dbgFlag) => {
        let base64 = new Base64();
        let intData = [];
        let outData = [];
        if (dbgFlag === undefined) dbgFlag = false;
        const nChunksIn = Math.ceil(inString.length / 4);
        if (dbgFlag) console.log('_unmapDataFromBase64 length in=' + inString.length + ' extra=' + inString.length%3)
        inString.padEnd(4 * nChunksIn, "====");
        for (let i0 = 0; i0 < nChunksIn; i0++) {
            const inSlice = inString.slice(i0 * 4, (i0 + 1) * 4);
            const data = base64.decode(inSlice);
            for (let i1 = 0; i1 < 3; i1++) {
                intData.push((data >> (8 * (2 - i1))) & 255);
            }
        }

        numBytes = 1 << (numBytes - 1);
        const nChunksOut = Math.ceil(intData.length / numBytes);
        //const signExtBits = (signExt === true) ? (~((1 << (numBytes << 3)) - 1)) | (1 << ((numBytes << 3) - 1)) : 0; // this are bits for high '1's OR-ed with sign bit pos so we can use this for test as well
        const signExtBits = (signExt === true) ? (-1 << (31 - (32 - (numBytes << 3)))) : 0; // this are bits for high '1's OR-ed with sign bit pos so we can use this for test as well
        if (dbgFlag) console.log("intData.length=" + intData.length + " numBytes=" + numBytes + " signExtBits=" + signExtBits + " nChunksOut =" + nChunksOut);
        for (let i0 = 0; i0 < nChunksOut; i0++) {
            let data = 0;
            for (let i1 = 0; i1 < numBytes; i1++) {
                data += (intData[i0 * numBytes + i1] << (8 * i1));
            }
            if ((data & signExtBits) !== 0)
                data = data | signExtBits;
            data *= scale;
            data += offset;
            outData.push(data);
        }
        if (dbgFlag) console.log('returning ' + outData.length + ' nOut=' + nChunksOut + ' b64 length in=' + inString.length + ' nChunksIn=' + nChunksIn)
        return outData;
    };

/**
 * convBase64ToBinaryString
 * This function returns Int8Array on success, otherwise - null
 * @param {any} dataB64
 * @param {any} expectedByteCount
 * Base64 string might have 'padding' bytes, use expectedByteCount to discard those in the returned byte string
 */
let convBase64ToByteStream =
    (dataB64, expectedByteCount) => {
        if (dataB64 == null) {
            console.log("error: dataB64 is null");
            return null;
        }
        // check if dataB64 is well-formed
        // 1. is it div by 4
        if (dataB64.length & 3) {
            console.log("error: dataB64 is not proper Base64 string");
            return null;
        }

        let targetByteCount = (dataB64.length / 4) * 3;
        if (expectedByteCount != null) {
            if (targetByteCount < expectedByteCount) {
                console.log(`Warning: encoded byte count(=${targetByteCount}) is less than expected(=${expectedByteCount})`);
            }
            else {
                targetByteCount = expectedByteCount;
            }
        }

        let byteStream = new Int8Array(targetByteCount);

        for (let chunkPos = 0, byteIdx = 0; chunkPos < dataB64.length; chunkPos += 4) {
            const chunk = dataB64.slice(chunkPos, chunkPos + 4);
            const chunkDec = Base64.prototype.decode(chunk); // this gets us 3 bytes
            for (let bitShift = 16; (0 <= bitShift) && (byteIdx < targetByteCount); bitShift -= 8) {
                byteStream[byteIdx++] = (chunkDec >> bitShift) & 0xFF;
            }
        }

        return byteStream;
    };

let isArray =
    (o) => {
        return ((o != null) && (Object.prototype.toString.call(o) === '[object Array]'));
    };

let checkIndexRangeBasic =
    (range) => {
        if (
            (!isArray(range))
            || (range.length < 2)
            || (!Number.isInteger(range[0]))
            || (!Number.isInteger(range[1]))
        )
            return false;
        if ((range[0] < 0) || (range[1] < range[0]))
            return false;
        return true;
    };

/**
 * Perform check for provided ranges
 *  - checking the indices
 *  - checking that subranges fall within range
 * @param {any} range
 * @param {any} subranges
 * 
 * returns an object with at least one boolean field: "result"
 * other fields within returned objects can be set to provided additional information explaining the failure
 */
let checkIndexSubRanges =
    (range, subranges) => {
        let ret = { "result": false, "reason": "not executed", "invalidSubRanges": null };

        if (!checkIndexRangeBasic(range)) {
            ret["reason"] = "Invalid range";
            return ret;
        }

        if ((!isArray(subranges)) || (subranges.length == 0)) {
            ret["reason"] = "subranges param is not an array or emtpy";
            return ret;
        }

        let foundBadSub = false;
        ret["reason"] = "";
        for (let si = 0; si < subranges.length; si++) {
            let subrange = subranges[si];
            if (
                (!checkIndexRangeBasic(subrange))
                || (subrange[0] < range[0])
                || (subrange[1] > range[1])
            ) {
                if (!foundBadSub) { // hit first error
                    ret["reason"] = "Invalid subrange:";
                    ret["invalidSubRanges"] = [];
                }
                foundBadSub = true;
                ret["reason"] += " " + si;
                ret["invalidSubRanges"].push(si);
                continue;
            }
        }

        ret["result"] = !foundBadSub;

        return ret;
    };

let getInvertedIndexSubranges =
    (range, subranges) => {
        if (!checkIndexSubRanges(range, subranges)["result"]) {
            console.log("invertedIndexSubranges: error - invalid subranges");
            return null;
        }

        let retRanges = [];

        let startIdx = range[0];

        for (let si = 0; si < subranges.length; si++) {
            let subrange = subranges[si];
            if (startIdx < subrange[0]) {
                retRanges.push([startIdx, (subrange[0] - 1)]);
            }
            startIdx = subrange[1] + 1;
        }

        if (startIdx <= range[1])
            retRanges.push([startIdx, range[1]]);

        // paranoia check
        if (!checkIndexSubRanges(range, retRanges)["result"]) {
            console.log("invertedIndexSubranges: error - invalid inverted subranges");
            return null;
        }

        return retRanges;
    };

/**
 * Extract min and MAX value found within ranges
 * WARNING: not doing any input checks, assuming the input data is valid (e.g. provided ranges are valid and within dataRange)
 * @param {any} data - data array
 * @param {any} dataRange - specifies what range "data" is covering
 * @param {any} subranges - specifies ranges to parse
 */
let findDataMinMax =
    (data, dataRange, subranges) => {
        let minval = null;
        let maxval = null;

        minval = maxval = data[subranges[0][0]];

        for (let ri = 0; ri < subranges.length; ri++) {
            const dataPosStart = subranges[ri][0] - dataRange[0];
            const dataPosStop = subranges[ri][1] - dataRange[0];
            for (let di = dataPosStart; di <= dataPosStop; di++) {
                const curval = data[di];
                if (curval < minval)
                    minval = curval;
                if (curval > maxval)
                    maxval = curval;
            }
        }

        if ((minval != null) && (maxval != null))
            return [minval, maxval];
        return [null, null];
    };

/**
 * WARNING: not doing any input checks, assuming the input data is valid (e.g. provided ranges are valid and within dataRange)
 * @param {any} fillVal
 * @param {any} data
 * @param {any} dataRange
 * @param {any} subranges - optional
 */
let fillDataRange =
    (fillVal, data, dataRange, subranges) => {
        let refsubranges = null;
        if (subranges != null)
            refsubranges = subranges;
        else
            refsubranges = dataRange;

        const rangeCheckResult = checkIndexSubRanges(dataRange, refsubranges)
        if (!rangeCheckResult["result"]) {
            console.log("fillDataRange: error - invalid subranges: " + JSON.stringify(dataRange));
            return false;
        }

        for (let ri = 0; ri < refsubranges.length; ri++) {
            const dataPosStart = subranges[ri][0] - dataRange[0];
            const dataPosStop = subranges[ri][1] - dataRange[0];
            for (let di = dataPosStart; di <= dataPosStop; di++) {
                data[di] = fillVal;
            }
        }

        return true;
    };

/**
 * This function adds missing data elements in case dataRange first index starts from non-0
 * Also , this function should deal with "increment" and populate skipped data.
 * @param {any} data
 * @param {any} dataRange
 * @param {any} interval
 * @param {any} floorVal
 */
let normalizeData =
    (data, dataRange, interval, floorVal) => {
        let retdata = [];
        if (floorVal == null)
            floorVal = 0;
        for (let i = 0; i < dataRange[0]; i++) {
            retdata.push(floorVal);
        }
        if (interval <= 1) {
            retdata = retdata.concat(data);
        }
        else {
            for (let i = 0; i < data.length; i++)
                for (let j = 0; j < interval; j++)
                    retdata.push(data[i]);
        }
        retdata.splice(dataRange[1]+1);
        return retdata;
    };

/**
 * WARNING: not doing any input checks for the time being 
 * @param {any} obj1
 * @param {any} obj2
 */
let joinDataRanges =
    (obj1, obj2) => {
        let retobj = { data: null, subranges: [] };

        retobj.data = obj1.data.slice(); // copying full array from obj1
        obj1.subranges.forEach(pair => { retobj.subranges.push(pair); });

        let subranges = obj2.subranges;
        for (let ri = 0; ri < subranges.length; ri++) {
            const dataPosStart = subranges[ri][0];
            const dataPosStop = subranges[ri][1];
            retobj.subranges.push(subranges[ri]);
            for (let di = dataPosStart; di <= dataPosStop; di++) {
                retobj.data[di] = obj2.data[di];
            }
        }
        retobj.subranges.sort(function (p1, p2) { return (p1[0] - p2[0]); });
        console.log(retobj.subranges);
        return retobj;
    };

/**
 * helper function to get ranges from lines[].testParameters.band
 * @param {any} queryResBandData
 */
let getToneRanges =
    (bandData) => {
        let bandsRanges = {
            "Discovery": { "us": [], "ds": [] }
            , "Medley": { "us": [], "ds": [] }
            , "Showtime": { "us": [], "ds": [] }
        };

        if (bandData != null) {
            for (let bi = 0; bi < bandData.length; bi++) {
                let [phaseStr, dirStr, bandIdx] = bandData[bi]["bandId"].split("_");
                dirStr = dirStr.toLowerCase();
                if ((bandsRanges[phaseStr] != null) && (bandsRanges[phaseStr][dirStr] != null)) {
                    let range = bandData[bi]["range"];
                    bandsRanges[phaseStr][dirStr].push([range["start"], range["stop"]]);
                }
            }
        }

        return bandsRanges;
    };

class CosSinTable {
    constructor() {
        this.tblSize = 0;
        this.cos = null;
        this.sin = null;
    }

    /*
       fftSize   ==>  2*pi
       fftSize/2 ==>  pi
       fftSize/4 ==>  pi/2

       let cosTable = new Array(fftSize / 2);
       let sinTable = new Array(fftSize / 2);
       cosTable[0] = 1;
       sinTable[0] = 0;
       for (let w_index = 1; w_index < (fftSize / 4); w_index++) {
           let cosVal = Math.cos(2 * Math.PI * w_index / fftSize);
           cosTable[w_index] = cosVal;
           sinTable[fftSize / 4 - w_index] = cosVal;
   
           cosTable[fftSize / 2 - w_index] = -cosVal;
           sinTable[fftSize / 4 + w_index] = cosVal;
       }
       cosTable[fftSize / 4] = 0;
       sinTable[fftSize / 4] = 1;
   */
    compute(fftSize) {
        if (fftSize == this.tblSize)
            return;

        let cosTable = this.cos = new Array(fftSize / 2);
        let sinTable = this.sin = new Array(fftSize / 2);
        cosTable[0] = 1;
        sinTable[0] = 0;
        for (let w_index = 1; w_index < (fftSize / 4); w_index++) {
            let cosVal = Math.cos(2 * Math.PI * w_index / fftSize);
            cosTable[w_index] = cosVal;
            sinTable[fftSize / 4 - w_index] = cosVal;

            cosTable[fftSize / 2 - w_index] = -cosVal;
            sinTable[fftSize / 4 + w_index] = cosVal;
        }
        cosTable[fftSize / 4] = 0;
        sinTable[fftSize / 4] = 1;

        this.tblSize = fftSize;
    }

}

const cosSinTbl = new CosSinTable();

function CplxSwap(a, b) {
/*
    let tmp = a.x;
    a.x = b.x;
    b.x = tmp;
    tmp = a.y;
    a.y = b.y;
    b.y = tmp;
*/
    let tmp = Object.create(a);
    Object.assign(tmp, a);
    Object.assign(a, b);
    Object.assign(b, tmp);
}

function CplxAdd(a, b) {
    return ({ x: a.x + b.x, y: a.y + b.y });
}

function CplxSub(a, b) {
    return ({ x: a.x - b.x, y: a.y - b.y });
}

function CplxMul(a, b) {
    return ({ x: a.x * b.x - a.y * b.y,  y: a.x * b.y + a.y * b.x  });
}

function BitReverse(inVal, nBits) {
    let z = 0x0000;
    let mask = 0x0001;
    
    for (let m = -(nBits - 1); m < nBits; m += 2) {
        if (m < 0)
            z |= ((inVal & mask) << -m);
        else
            z |= ((inVal & mask) >> m);

        mask <<= 1;
    }

    return (z);
}

function BitReverseInput(fftData, fftSize)
{
    let fftSizeBits = Math.log2(fftSize);

    for (let k = 1; k < fftSize; k++) {
        let m = BitReverse(k, fftSizeBits);
        if (m >= k)
            CplxSwap(fftData[k], fftData[m]);
    }
}

function DITFFTButterfly(a, b, w)
{
    let t = CplxMul(b, w);
    /* A = a + b*W(N,k)
     * B = a - b*W(N,k)
     */
    Object.assign(b, CplxSub(a, t));
    Object.assign(a, CplxAdd(a, t));
}

function IFFT(fftData, fftSize) {
    let num_stages = Math.log2(fftSize);
    let a_index, b_index, w_index;
    //console.log("num_stages=" + num_stages);

/*
    let expTable = [];
    for (let w_index = 0; w_index < (fftSize / 2); w_index++)
        expTable.push ( { x: Math.cos(2 * Math.PI * w_index / fftSize), y: Math.sin(2 * Math.PI * w_index / fftSize) } );
*/

    cosSinTbl.compute(fftSize);
    let cosTable = cosSinTbl.cos;
    let sinTable = cosSinTbl.sin;

    BitReverseInput(fftData, fftSize);

    for (let stage = 0; stage < num_stages; stage++) {
        let nsubstages = (1 << (num_stages - stage - 1));
        let index_offset = (1 << stage);
        let nbutterflies_per_substage = (1 << stage);

        for (let substage = 0; substage < nsubstages; substage++) {
            if (substage == 0)
                a_index = 0;
            else
                a_index = (substage << 1) * nbutterflies_per_substage;

            w_index = 0;
            for (let butterfly = 0; butterfly < nbutterflies_per_substage; butterfly++) {
                b_index = a_index + index_offset;

                //DITFFTButterfly(fftData[a_index], fftData[b_index], expTable[w_index]);
                DITFFTButterfly(fftData[a_index], fftData[b_index], { x: cosTable[w_index], y: sinTable[w_index] });

                a_index = a_index + 1;
                w_index = w_index + nsubstages;
            }
        }
    }
}

function _FFT(fftData, fftSize) {
    let num_stages = Math.log2(fftSize);
    let a_index, b_index, w_index;
    //console.log("num_stages=" + num_stages);

    /*
        let expTable = [];
        for (let w_index = 0; w_index < (fftSize / 2); w_index++)
            expTable.push ( { x: Math.cos(2 * Math.PI * w_index / fftSize), y: -Math.sin(2 * Math.PI * w_index / fftSize) } );
    */

    cosSinTbl.compute(fftSize);
    let cosTable = cosSinTbl.cos;
    let sinTable = cosSinTbl.sin;

    BitReverseInput(fftData, fftSize);

    for (let stage = 0; stage < num_stages; stage++) {
        let nsubstages = (1 << (num_stages - stage - 1));
        let index_offset = (1 << stage);
        let nbutterflies_per_substage = (1 << stage);

        for (let substage = 0; substage < nsubstages; substage++) {
            if (substage == 0)
                a_index = 0;
            else
                a_index = (substage << 1) * nbutterflies_per_substage;

            w_index = 0;
            for (let butterfly = 0; butterfly < nbutterflies_per_substage; butterfly++) {
                b_index = a_index + index_offset;

                //DITFFTButterfly(fftData[a_index], fftData[b_index], expTable[w_index]);
                DITFFTButterfly(fftData[a_index], fftData[b_index], { x: cosTable[w_index], y: -sinTable[w_index] });

                a_index = a_index + 1;
                w_index = w_index + nsubstages;
            }
        }
    }
}

function FFT(fftIn, inSize) {
    let fftData = [];
    for (let i = 0; i < inSize; i++) {
        fftData.push({ x: fftIn[i], y: 0 });
    }
    _FFT(fftData, inSize);
    return fftData;
}

export {
    _unmapDataFromBase64
    , convBase64ToByteStream
    , isArray
    , checkIndexRangeBasic
    , checkIndexSubRanges
    , getInvertedIndexSubranges
    , findDataMinMax
    , fillDataRange
    , normalizeData
    , joinDataRanges
    , getToneRanges
    , IFFT
    , _FFT
    , FFT
};
