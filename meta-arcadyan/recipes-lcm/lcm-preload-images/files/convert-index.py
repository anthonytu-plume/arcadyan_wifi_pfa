#!/usr/bin/env python3
"""Rewrite an OCI index.json the way rlyeh does after a successful pull.

usage: convert-index.py <oci_dir> <index.json> <du_uuid> <ee_name> <uri> <title> <vendor> <description>

The DUID is derived the same way timingila does it for Device.SoftwareModules.InstallDU():
    DUID = uuid5(namespace = <du_uuid>, name = <ee_name>)       (ee_name is e.g. "generic")
title/vendor/description are taken from the manifest blob's annotations when
present (this is what rlyeh itself does on a pull); the command line values
are only fallbacks.
"""
import json, os, sys, uuid

oci_dir, idx_path, du_uuid, ee_name, uri, title, vendor, desc = sys.argv[1:9]
OCI = "org.opencontainers.image."
LCM = "com.softathome.image."

u = uuid.UUID(du_uuid)
if u.version != 5:
    sys.exit("DU UUID must be an RFC 4122 version 5 UUID (timingila rejects others): " + du_uuid)
duid = str(uuid.uuid5(u, ee_name))
print("DU UUID %s + EE '%s' -> DUID %s" % (du_uuid, ee_name, duid))

with open(idx_path) as f:
    idx = json.load(f)

for m in idx["manifests"]:
    a = m.setdefault("annotations", {})
    if OCI + "ref.name" not in a:
        sys.exit("manifest has no " + OCI + "ref.name")

    algo, digest = m["digest"].split(":", 1)
    with open(os.path.join(oci_dir, "blobs", algo, digest)) as f:
        mf_ann = json.load(f).get("annotations", {})

    a[LCM + "duid"] = duid
    a[LCM + "uri"] = uri
    a[LCM + "markforremoval"] = "0"
    a[OCI + "title"] = mf_ann.get(OCI + "title", title)
    a[OCI + "vendor"] = mf_ann.get(OCI + "vendor", vendor)
    a[OCI + "description"] = mf_ann.get(OCI + "description", desc)

with open(idx_path, "w") as f:
    json.dump(idx, f, indent=2)
