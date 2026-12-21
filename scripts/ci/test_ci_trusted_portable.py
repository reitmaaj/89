import hashlib
import json
import unittest
from datetime import datetime, timezone

from fingerprint import fingerprint
from equivalence_manifest import expected_configurations
from trusted_portable import matching, policy, verify_run


class TrustedPortableTest(unittest.TestCase):
    def setUp(self):
        self.now = 1800000000
        self.approved = {
            "image": "ghcr.io/reitmaaj/89-ci@sha256:" + "a" * 64,
            "publisher_sha": "b" * 40, "equivalence_sha": "c" * 40,
            "manifest_sha256": "d" * 64, "run_id": 123,
            "expires_at": self.now + 3600,
        }
        self.entries = {"libmcmc89/src/test.c": ("100644", "blob", "e" * 40)}
        self.rows = [
            {"library": lib, "profile": "/".join((compiler, standard, mode)),
             "source": fingerprint(self.entries, lib, "/".join((compiler, standard, mode))),
             "outcome": "success",
             "comparison_digests": {name: "f" * 64 for name in
                                    ("host-commands.json", "container-commands.json",
                                     "inventory.txt", "host-root.txt")}}
            for lib, compiler, standard, mode in sorted(expected_configurations())]

    def manifest(self, rows=None):
        data = json.dumps({"schema": "ci-equivalence-v1",
                           "image": self.approved["image"],
                           "checkout": self.approved["equivalence_sha"],
                           "observations": self.rows if rows is None else rows}).encode()
        self.approved["manifest_sha256"] = hashlib.sha256(data).hexdigest()
        return data

    def test_exact_profiles_only(self):
        data = self.manifest()
        self.assertEqual(len(matching(data, self.approved, self.entries)), 132)
        changed = dict(self.entries)
        changed["libmcmc89/src/test.c"] = ("100644", "blob", "9" * 40)
        matches = matching(data, self.approved, changed)
        self.assertEqual(len(matches), 120)
        self.assertFalse(any(k.startswith("libmcmc89/") for k in matches))

    def test_incomplete_duplicate_and_failed_profiles_rejected(self):
        for rows in (self.rows[:-1], self.rows + self.rows[:1],
                     [dict(self.rows[0], outcome="failure")] + self.rows[1:]):
            with self.assertRaises(ValueError):
                matching(self.manifest(rows), self.approved, self.entries)

    def test_tampered_manifest_rejected(self):
        data = self.manifest()
        with self.assertRaises(ValueError):
            matching(data + b" ", self.approved, self.entries)

    def test_policy_requires_digest_and_short_expiry(self):
        self.assertEqual(policy(json.dumps(self.approved), "reitmaaj/89", self.now), self.approved)
        for change in ({"image": "ghcr.io/reitmaaj/89-ci:main"},
                       {"expires_at": self.now}, {"expires_at": self.now + 8 * 86400},
                       {"equivalence_sha": "main"}):
            with self.assertRaises(ValueError):
                policy(json.dumps(dict(self.approved, **change)), "reitmaaj/89", self.now)

    def test_only_recent_successful_main_dispatch(self):
        run = {"conclusion": "success", "headBranch": "main", "event": "workflow_dispatch",
               "headSha": self.approved["equivalence_sha"],
               "createdAt": datetime.fromtimestamp(self.now - 60, timezone.utc).isoformat()}
        verify_run(run, self.approved, self.now)
        for change in ({"conclusion": "failure"}, {"headBranch": "feature"},
                       {"headSha": "a" * 40}, {"event": "pull_request"},
                       {"createdAt": datetime.fromtimestamp(self.now - 8*86400, timezone.utc).isoformat()}):
            with self.assertRaises(ValueError):
                verify_run(dict(run, **change), self.approved, self.now)
