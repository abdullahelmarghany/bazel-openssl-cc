import os
import unittest
from unittest.mock import patch

from generate_constants import _hermetic_env


class EnvironmentTest(unittest.TestCase):
    def test_host_configuration_is_not_inherited(self):
        with patch.dict(os.environ, {
            "CFLAGS": "-DHOST_CONTAMINATION",
            "CPATH": "/host/include",
            "LD_PRELOAD": "/host/library.so",
            "PERL5OPT": "-MHostModule",
            "SOURCE_DATE_EPOCH": "0",
            "OSSL_COPYRIGHT_YEAR": "2099",
            "LC_ALL": "host_locale",
        }):
            environment = _hermetic_env()
        for key in ("CFLAGS", "CPATH", "LD_PRELOAD", "PERL5OPT"):
            self.assertNotIn(key, environment)
        self.assertEqual(environment["SOURCE_DATE_EPOCH"], "443779200")
        self.assertEqual(environment["OSSL_COPYRIGHT_YEAR"], "1984")
        self.assertEqual(environment["LC_ALL"], "C")
        self.assertEqual(environment["TZ"], "UTC")


if __name__ == "__main__":
    unittest.main()
