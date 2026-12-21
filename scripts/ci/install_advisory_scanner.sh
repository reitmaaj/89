#!/bin/bash
set -euo pipefail
venv=$1
python3 -m venv "$venv"
"$venv/bin/pip" install 'cve-bin-tool @ git+https://github.com/ossf/cve-bin-tool.git@205a3a9fa1b458a340289a563d260c65b223d85e'
"$venv/bin/python" - <<'PY'
from importlib.metadata import distribution
import json
d = distribution("cve-bin-tool")
assert d.version == "3.4.1", d.version
assert json.loads(d.read_text("direct_url.json"))["vcs_info"]["commit_id"] == "205a3a9fa1b458a340289a563d260c65b223d85e"
from cve_bin_tool.database_defaults import NVD_VERSION
assert NVD_VERSION == "2.0"
PY
