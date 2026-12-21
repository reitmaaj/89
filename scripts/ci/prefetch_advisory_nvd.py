"""Warm only raw mirror files with the pinned scanner's own hash checks.

Raw files never qualify as a verified database. The full refresh rechecks
mirror metadata and checksums before consuming them.
"""
import asyncio
import importlib.metadata
from pathlib import Path


async def prefetch():
    if importlib.metadata.version("cve-bin-tool") != "3.4":
        raise RuntimeError("Revalidate the NVD prefetch for this scanner")
    from cve_bin_tool.data_sources.nvd_source import NVD_Source
    source = NVD_Source(nvd_type="json-mirror")
    Path(source.cachedir).mkdir(parents=True, exist_ok=True)
    await source.fetch_cves()


if __name__ == "__main__":
    asyncio.run(prefetch())
