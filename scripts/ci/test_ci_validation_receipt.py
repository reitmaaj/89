import unittest
from validation_receipt import SCHEMA, candidate_match


class ReceiptTest(unittest.TestCase):
    def setUp(self):
        self.current = {"schema": SCHEMA, "library": "libx89", "profile": "gcc/c89/debug",
                        "source": "a", "environment": "b", "outcome": "not-executed"}
        self.previous = dict(self.current, outcome="success")

    def test_exact_observation(self):
        self.assertTrue(candidate_match(self.current, self.previous))

    def test_mismatch_and_missing_fields(self):
        for key in ("schema", "library", "profile", "source", "environment"):
            self.assertFalse(candidate_match(self.current, dict(self.previous, **{key: "x"})))
            missing = dict(self.previous)
            del missing[key]
            self.assertFalse(candidate_match(self.current, missing))

    def test_failed_cancelled_skipped_not_reusable(self):
        for result in ("failure", "cancelled", "skipped", "not-executed", None):
            self.assertFalse(candidate_match(self.current, dict(self.previous, outcome=result)))
