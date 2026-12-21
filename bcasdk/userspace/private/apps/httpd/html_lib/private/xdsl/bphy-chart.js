/******************************************************************************
*  Copyright (C) 2019 Broadcom.
*  The term "Broadcom" refers to Broadcom Inc. and/or its subsidiaries.
*  See broadcom-bas-license.txt for terms and conditions.
******************************************************************************/

class BPhyChart extends HTMLElement {
    constructor(options) {
        super();

        this._options = options;
        this._template = document.createElement('template');

        // Must inject css into shadow dom.
        // ref. https://github.com/chartjs/Chart.js/issues/5763
        this._template.innerHTML = `
            <link rel="stylesheet" href="/lib/public/bootstrap/bootstrap.min.css" />
            <link rel="stylesheet" href="/lib/public/fontawesome/all.min.css" />
            <link rel="stylesheet" href="/lib/public/chart.js/Chart.min.css" />
        `;
    }

    update(params) {
    }
}

export { BPhyChart }
