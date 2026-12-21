"""Version-bound compatibility fix for CVE Binary Tool 3.4's GAD YAML loader.

A GitLab advisory file may contain multiple YAML documents. Parse every
document with the existing SafeLoader rather than dropping the feed or
catching parsing failures. Remove this patch when the pinned release fixes it.
"""
import asyncio
import importlib.metadata
import importlib.util
from pathlib import Path
import tempfile
from types import SimpleNamespace


def patch_and_test():
    if importlib.metadata.version("cve-bin-tool") != "3.4":
        raise RuntimeError("Revalidate the GAD compatibility patch for this version")
    spec = importlib.util.find_spec("cve_bin_tool.data_sources.gad_source")
    if spec is None or spec.origin is None:
        raise RuntimeError("Could not locate GAD data source")
    path = Path(spec.origin)
    old = """                data = yaml.load(r, Loader=SafeLoader)

                self.all_cve_entries.append(data)"""
    new = """                for data in yaml.load_all(r, Loader=SafeLoader):
                    if data is not None:
                        if not isinstance(data, dict):
                            raise ValueError(f"Non-mapping advisory document in {file}")
                        self.all_cve_entries.append(data)"""
    source = path.read_text(encoding="utf-8")
    if source.count(old) != 1:
        raise RuntimeError("Unexpected GAD loader; revalidate compatibility patch")
    path.write_text(source.replace(old, new), encoding="utf-8")

    # Exercise the actual installed loader against single- and multi-document
    # advisories, including an empty YAML document.
    from cve_bin_tool.data_sources.gad_source import GAD_Source
    with tempfile.TemporaryDirectory() as work:
        root = Path(work)
        (root / "one.yml").write_text("identifier: CVE-TEST-1\n", encoding="utf-8")
        (root / "multi.yml").write_text(
            "identifier: CVE-TEST-2\n---\n---\nidentifier: CVE-TEST-3\n",
            encoding="utf-8")
        state = SimpleNamespace(gad_path=work, time_of_last_update=None)
        asyncio.run(GAD_Source.update_cve_entries(state))
        identifiers = sorted(item["identifier"] for item in state.all_cve_entries)
        if identifiers != ["CVE-TEST-1", "CVE-TEST-2", "CVE-TEST-3"]:
            raise RuntimeError("GAD multi-document regression failed")
        (root / "invalid.yml").write_text("[not, a, mapping]\n", encoding="utf-8")
        try:
            asyncio.run(GAD_Source.update_cve_entries(state))
        except ValueError:
            pass
        else:
            raise RuntimeError("Invalid advisory unexpectedly accepted")


if __name__ == "__main__":
    patch_and_test()
