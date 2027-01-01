"""Tests of tools/sdk_libraries.py. Run: python3 -m unittest discover -s tests/tools"""
import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "tools"))

from sdk_libraries import parse_static_plugins, select_sdk_libraries, static_plugins_source  # noqa: E402

MACOS = [
    "libAmplitude.dylib",
    "libAmplitude_d.dylib",
    "libAmplitudeVorbis.dylib",
    "libAmplitudeVorbis_d.dylib",
    "libtbb.12.dylib",
]


class SelectSdkLibraries(unittest.TestCase):
    def test_debug_drops_the_release_twins(self):
        self.assertEqual(
            select_sdk_libraries(MACOS, True),
            ["libAmplitudeVorbis_d.dylib", "libAmplitude_d.dylib", "libtbb.12.dylib"],
        )

    def test_release_drops_the_debug_libraries(self):
        self.assertEqual(
            select_sdk_libraries(MACOS, False),
            ["libAmplitude.dylib", "libAmplitudeVorbis.dylib", "libtbb.12.dylib"],
        )

    def test_a_debug_library_without_a_twin_is_still_debug(self):
        self.assertEqual(select_sdk_libraries(["AmplitudeFlac_d.dll"], False), [])
        self.assertEqual(select_sdk_libraries(["AmplitudeFlac_d.dll"], True), ["AmplitudeFlac_d.dll"])

    def test_a_dependency_is_kept_in_both_configurations(self):
        for want_debug in (True, False):
            self.assertEqual(select_sdk_libraries(["libtbb.so.12"], want_debug), ["libtbb.so.12"])

    def test_files_that_are_not_shared_libraries_are_ignored(self):
        names = ["Amplitude_d.lib", "Amplitude_d.pdb", ".DS_Store", "Amplitude_d.dll"]
        self.assertEqual(select_sdk_libraries(names, True), ["Amplitude_d.dll"])


class StaticPlugins(unittest.TestCase):
    def test_no_option_links_nothing(self):
        self.assertEqual(parse_static_plugins(""), [])

    def test_entries_are_name_and_path(self):
        here = os.path.abspath(__file__)
        self.assertEqual(parse_static_plugins("A:{0}, B_2:{0}".format(here)), [("A", here), ("B_2", here)])

    def test_a_windows_drive_letter_stays_in_the_path(self):
        with self.assertRaisesRegex(ValueError, r'library of A does not exist: "C:\\libs\\A.lib"'):
            parse_static_plugins("A:C:\\libs\\A.lib")

    def test_a_bad_entry_is_refused(self):
        for entry in ("A", "A:", ":/lib.a", "not a name:/lib.a", "1A:/lib.a"):
            with self.assertRaisesRegex(ValueError, "is not <Name>"):
                parse_static_plugins(entry)

    def test_every_plugin_is_referenced_once(self):
        source = static_plugins_source([("A", "/a.a"), ("B", "/b.a")])
        self.assertEqual(source.count("AM_STATIC_LINK_PLUGIN("), 2)
        self.assertIn("AM_STATIC_LINK_PLUGIN(B)", source)


if __name__ == "__main__":
    unittest.main()
