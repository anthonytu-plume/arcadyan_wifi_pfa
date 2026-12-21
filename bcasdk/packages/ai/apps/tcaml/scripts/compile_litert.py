#!/usr/bin/env python3
# <:copyright-BRCM:2026:proprietary:standard
# 
#    Copyright (c) 2026 Broadcom
#    All Rights Reserved
# 
#  This program is the proprietary software of Broadcom and/or its
#  licensors, and may only be used, duplicated, modified or distributed pursuant
#  to the terms and conditions of a separate, written license agreement executed
#  between you and Broadcom (an "Authorized License").  Except as set forth in
#  an Authorized License, Broadcom grants no license (express or implied), right
#  to use, or waiver of any kind with respect to the Software, and Broadcom
#  expressly reserves all rights in and to the Software and all intellectual
#  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
#  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
#  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
# 
#  Except as expressly set forth in the Authorized License,
# 
#  1. This program, including its structure, sequence and organization,
#     constitutes the valuable trade secrets of Broadcom, and you shall use
#     all reasonable efforts to protect the confidentiality thereof, and to
#     use this information only in connection with your use of Broadcom
#     integrated circuit products.
# 
#  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
#     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
#     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
#     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
#     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
#     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
#     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
#     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
#     PERFORMANCE OF THE SOFTWARE.
# 
#  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
#     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
#     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
#     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
#     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
#     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
#     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
#     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
#     LIMITED REMEDY.
# :>
"""Compile the selected TCAML model, preserving provenance and atomic outputs."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile


def digest(path):
    checksum = hashlib.sha256()
    with path.open("rb") as source:
        for block in iter(lambda: source.read(1024 * 1024), b""):
            checksum.update(block)
    return checksum.hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", type=Path, required=True)
    parser.add_argument("--plugin-dir", type=Path, required=True)
    parser.add_argument("--platform", required=True)
    parser.add_argument("--model", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    plugin = args.plugin_dir / "libLiteRtCompilerPlugin_bstorm.so"
    provenance = {
        "platform": args.platform,
        "model_sha256": digest(args.model),
        "compiler_sha256": digest(args.compiler),
        "plugin_sha256": digest(plugin),
        "helper_sha256": digest(Path(__file__)),
    }
    stamp = args.output.with_name(args.output.name + ".json")
    if args.output.is_file() and stamp.is_file():
        try:
            saved = json.loads(stamp.read_text())
            if all(saved.get(key) == value for key, value in provenance.items()) and \
                    saved.get("output_sha256") == digest(args.output):
                print("TCAML AOT model is current: {} ({})".format(args.output, args.platform))
                return
        except (ValueError, OSError):
            pass

    args.output.parent.mkdir(parents=True, exist_ok=True)
    fd, temp_name = tempfile.mkstemp(prefix=args.output.name + ".", dir=str(args.output.parent))
    os.close(fd)
    temporary = Path(temp_name)
    temp_stamp = None
    try:
        command = [str(args.compiler), "--cmd", "apply", "--libs", str(args.plugin_dir),
                   "--soc_manufacturer", "Broadcom", "--soc_model", args.platform,
                   "--model", str(args.model), "--o", str(temporary)]
        print("Compiling TCAML AOT model for {}: {}".format(args.platform, args.model), flush=True)
        subprocess.run(command, check=True)
        data = temporary.read_bytes()
        if len(data) < 8 or data[4:8] != b"TFL3" or b"LiteRtStamp" not in data:
            raise RuntimeError("Compiler did not produce a LiteRT AOT model")
        provenance["output_sha256"] = digest(temporary)
        fd, stamp_name = tempfile.mkstemp(prefix=stamp.name + ".", dir=str(stamp.parent))
        temp_stamp = Path(stamp_name)
        with os.fdopen(fd, "w") as target:
            json.dump(provenance, target, sort_keys=True, indent=2)
            target.write("\n")
        os.replace(str(temporary), str(args.output))
        os.replace(str(temp_stamp), str(stamp))
        print("Compiled TCAML AOT model: {}".format(args.output))
    finally:
        if temporary.exists():
            temporary.unlink()
        if temp_stamp is not None and temp_stamp.exists():
            temp_stamp.unlink()


if __name__ == "__main__":
    main()
