#!/usr/bin/env python
import os
import shutil
import sys

sys.path.insert(0, Dir("#tools").abspath)

from sdk_libraries import parse_static_plugins, select_sdk_libraries, static_plugins_source

PLUGIN_NAME = "libamplitudeaudio"
ADDON_DIR = "demo/addons/AmplitudeAudio"

# Sources that still belong to the pre-rewrite plugin. They are excluded from
# the build until the task that rewrites each of them removes it from this list.
LEGACY_EXCLUDE = []

# SDK-free / Godot-free sources compiled into the unit-test program (tests=yes).
# Each task appends its own entries.
UNIT_TEST_SOURCES = [
    "src/runtime/main_thread_queue.cpp",
    "src/runtime/bank_registry.cpp",
    "src/runtime/coordinates.cpp",
    "src/core/amplitude_config.cpp",
    "src/types/reference_resolver.cpp",
    "src/types/callback_state.cpp",
    "src/spatial/spatial_math.cpp",
    "src/spatial/absorption.cpp",
    "src/spatial/polyline_sampling.cpp",
    "src/spatial/spatial_processor.cpp",
    "src/spatial/spatial_world.cpp",
    "src/spatial/obstruction_math.cpp",
    "src/spatial/obstruction_surfaces.cpp",
    "src/spatial/occlusion_processor.cpp",
    "src/editor_model/debouncer.cpp",
    "src/editor_model/json.cpp",
    "src/editor_model/project_index.cpp",
    "src/editor_model/picker_model.cpp",
    "src/editor_model/shape_outlines.cpp",
    "src/editor_model/export_rules.cpp",
    "src/editor_model/source_scan.cpp",
]

# Maps a (godot platform, arch) pair to the SDK's lib/<dir> name.
SDK_PLATFORM_DIRS = {
    ("windows", "x86_64"): "x64-windows",
    ("linux", "x86_64"): "x86_64-linux",
    ("macos", "arm64"): "arm64-macosx",
    ("macos", "x86_64"): "x86_64-macosx",
    ("ios", "arm64"): "arm64-iphoneos",
    ("android", "arm64"): "arm64-v8a-android",
    ("android", "x86_64"): "x86_64-android",
}


def sdk_platform_dir(platform, arch):
    """Return the SDK lib sub-directory for the given Godot platform/arch."""
    try:
        return SDK_PLATFORM_DIRS[(platform, arch)]
    except KeyError:
        raise ValueError("Unsupported platform/arch combination: {}/{}".format(platform, arch))


def sdk_config_defines(platform, arch, use_llvm=False):
    """Platform/compiler/arch defines the SDK headers expect (mirrors the SDK's DetectPlatform.cmake)."""
    apple = platform in ("macos", "ios")
    flags = {
        "AM_PLATFORM_WIN": platform == "windows",
        "AM_PLATFORM_LINUX": platform == "linux",
        "AM_PLATFORM_APPLE": apple,
        "AM_PLATFORM_MACOS": platform == "macos",
        "AM_PLATFORM_IOS": platform == "ios",
        "AM_PLATFORM_ANDROID": platform == "android",
        "AM_PLATFORM_UNIX": platform != "windows",
        "AM_PLATFORM_EMSCRIPTEN": False,
        "AM_COMPILER_CLANG": apple or platform == "android" or use_llvm,
        "AM_COMPILER_GCC": platform == "linux" and not use_llvm,
        "AM_COMPILER_MSVC": platform == "windows",
        "AM_ARCH_X86_64": arch == "x86_64",
        "AM_ARCH_X86": arch == "x86_32",
        "AM_ARCH_ARM_64": arch == "arm64",
        "AM_ARCH_ARM_V7": arch == "arm32",
        "AM_ARCH_ARM": arch in ("arm64", "arm32"),
    }
    return [(name, 1 if value else 0) for name, value in flags.items()]


def replace_cxx_std(environment, flag):
    """Drop every -std=/ /std: flag from CXXFLAGS and CCFLAGS, then set a single one.

    godot-cpp passes C++17; appending a second flag triggers MSVC warning D9025
    and relies on "last one wins" elsewhere, so replace instead.
    """
    for key in ("CXXFLAGS", "CCFLAGS"):
        kept = [f for f in environment.get(key, []) if not str(f).startswith(("-std=", "/std:"))]
        environment[key] = kept
    environment.Append(CXXFLAGS=[flag])


def sdk_shared_extension(platform):
    return {"windows": "dll", "linux": "so", "android": "so"}.get(platform, "dylib")


def sdk_shared_file(platform, lib_name):
    prefix = "" if platform == "windows" else "lib"
    return "{}{}.{}".format(prefix, lib_name, sdk_shared_extension(platform))


def write_ios_info_plist(framework_dir, lib_name, min_ios_version):
    """Write the Info.plist an iOS framework needs next to its binary."""
    os.makedirs(framework_dir, exist_ok=True)
    plist = """<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
<key>CFBundleShortVersionString</key>
<string>1.0</string>
<key>CFBundleIdentifier</key>
<string>com.gdextension.framework.{name}</string>
<key>CFBundleName</key>
<string>{name}</string>
<key>CFBundleExecutable</key>
<string>{name}</string>
<key>DTPlatformName</key>
<string>iphoneos</string>
<key>CFBundleInfoDictionaryVersion</key>
<string>6.0</string>
<key>CFBundleVersion</key>
<string>1</string>
<key>CFBundlePackageType</key>
<string>FMWK</string>
<key>MinimumOSVersion</key>
<string>{min_version}</string>
</dict>
</plist>
""".format(name=lib_name, min_version=min_ios_version)
    with open(os.path.join(framework_dir, "Info.plist"), "w") as f:
        f.write(plist)


# The SDK is built for iOS 15, and godot-cpp asks for 12 by default.
ARGUMENTS.setdefault("ios_min_version", "15.0")

env = SConscript("godot-cpp/SConstruct")

opts = Variables([], ARGUMENTS)
opts.Add("am_sdk_path", "Path to an installed Amplitude Audio SDK", os.environ.get("AM_SDK_PATH", ""))
opts.Add(EnumVariable("tests", "Build the unit-test program instead of the extension", "no", ["yes", "no"]))
opts.Add(EnumVariable("coverage", "Instrument the unit-test program with gcov (tests=yes only)", "no", ["yes", "no"]))
opts.Add(
    "static_plugins",
    "SDK plugins to link into the extension: <Name>:<static library>[,<Name>:<static library>...], where <Name> is the "
    "identifier the plugin gives to AM_DEFINE_PLUGIN. A .cpp file is built into a library first",
    "",
)
opts.Update(env)
Help(opts.GenerateHelpText(env))

am_sdk_path = env["am_sdk_path"]
if not am_sdk_path:
    print("AM_SDK_PATH is not set; point it to an installed Amplitude SDK")
    Exit(1)

platform = env["platform"]
arch = env["arch"]
target = env["target"]

if env["tests"] == "yes" and platform == "macos" and arch == "universal":
    # The unit-test program is a host executable: a missing arch= means "this machine".
    import platform as host_platform

    arch = "arm64" if host_platform.machine() in ("arm64", "aarch64") else "x86_64"

try:
    sdk_dir = sdk_platform_dir(platform, arch)
except ValueError as e:
    print(e)
    Exit(1)

sdk_lib_dir = os.path.join(am_sdk_path, "lib", sdk_dir, "shared")
sdk_static_dir = os.path.join(am_sdk_path, "lib", sdk_dir, "static")
sdk_lib_name = "Amplitude" if target == "template_release" else "Amplitude_d"

# iOS always links the SDK static library (no shared library, no copy step).
link_sdk_statically = platform == "ios"
sdk_static_lib = os.path.join(sdk_static_dir, "lib{}.a".format(sdk_lib_name))
is_msvc = bool(env.get("is_msvc"))

if link_sdk_statically:
    sdk_found = os.path.isfile(sdk_static_lib)
else:
    sdk_found = os.path.isdir(sdk_lib_dir)
    if platform == "windows" and is_msvc:
        # The import library is needed at link time, in addition to the DLL.
        sdk_found = sdk_found and os.path.isfile(os.path.join(sdk_lib_dir, sdk_lib_name + ".lib"))

if not sdk_found:
    print("Amplitude SDK for {} not found in AM_SDK_PATH".format(sdk_dir))
    Exit(1)

env.Append(CPPPATH=["src/", os.path.join(am_sdk_path, "include")])
env.Append(CPPDEFINES=["AM_BUILDSYSTEM_STATIC" if link_sdk_statically else "AM_BUILDSYSTEM_SHARED"])
env.Append(CPPDEFINES=sdk_config_defines(platform, arch, bool(env.get("use_llvm"))))
if target == "template_release":
    env.Append(CPPDEFINES=["AM_NO_ASSERTS", "AM_NO_MEMORY_STATS"])
if link_sdk_statically:
    env.Append(LIBS=[File(sdk_static_lib)])
    # godot-cpp gives the minimum version to the compiler only: the library would ask for the iOS of the Xcode that links it.
    min_version_flag = "-mios-simulator-version-min=" if env["ios_simulator"] else "-miphoneos-version-min="
    env.Append(LINKFLAGS=[min_version_flag + env["ios_min_version"]])
    # A static library does not bring the system frameworks that it uses.
    for framework_name in ("Foundation", "AVFoundation", "AudioToolbox", "CoreAudio", "CoreFoundation", "Accelerate"):
        env.Append(LINKFLAGS=["-framework", framework_name])
else:
    env.Append(LIBPATH=[sdk_lib_dir])
    env.Append(LIBS=[sdk_lib_name])

# The SDK headers use C++20 (std::span); replace godot-cpp's C++17 flag.
replace_cxx_std(env, "/std:c++20" if is_msvc else "-std=c++20")

if is_msvc:
    # The SDK is built against the dynamic CRT. godot-cpp (use_static_cpp=True by default)
    # adds /MT, so strip it rather than change the option: appending /MD next to it gives D9025.
    env["CCFLAGS"] = [f for f in env.get("CCFLAGS", []) if str(f) not in ("/MT", "/MTd")]
    env.Append(CCFLAGS=["/MD"])
elif platform == "macos":
    # @loader_path/.. is the entry that serves both the editor bin layout (the SDK dylib sits in
    # bin/<platform>, next to the .framework folder) and exported apps.
    env.Append(LINKFLAGS=["-Wl,-rpath,@loader_path", "-Wl,-rpath,@loader_path/.."])
elif platform in ("linux", "android"):
    # Note: on Android $ORIGIN has no effect; the loader resolves libraries from the APK's lib/<abi>/.
    env.Append(LINKFLAGS=["-Wl,-rpath,'$$ORIGIN'"])


def collect_sources():
    globs = ["src/*.cpp", "src/core/*.cpp", "src/io/*.cpp", "src/runtime/*.cpp", "src/scene/*.cpp", "src/spatial/*.cpp", "src/types/*.cpp"]
    if env["target"] == "editor":
        # Editor-only code never reaches the template builds.
        globs += ["src/editor/*.cpp", "src/editor_model/*.cpp"]
    excluded = {os.path.normpath(p) for p in LEGACY_EXCLUDE}
    found = []
    for pattern in globs:
        for node in Glob(pattern):
            if os.path.normpath(str(node)) not in excluded:
                found.append(node)
    return found


sources = collect_sources()
if target == "editor":
    # Class reference docs (doc_classes/*.xml) are embedded in editor builds for Godot's built-in help.
    sources.append(env.GodotCPPDocData("src/gen/doc_data.gen.cpp", source=Glob("doc_classes/*.xml")))

try:
    static_plugins = parse_static_plugins(env["static_plugins"])
except ValueError as e:
    print(e)
    Exit(1)

if static_plugins:

    def write_static_plugins(target, source, env):
        with open(str(target[0]), "w") as f:
            f.write(source[0].get_contents().decode("utf-8"))
        return None

    # Without these references the linker would drop the plugins: nothing else names them.
    sources += env.SharedObject(
        env.Command(
            "src/gen/static_plugins.gen.cpp", Value(static_plugins_source(static_plugins)), write_static_plugins
        )
    )

    def static_plugin_library(name, path):
        """Link a library as it is; build a source file into one first (tests/static_plugin)."""
        if not path.endswith(".cpp"):
            return File(path)
        plugin_env = env.Clone()
        plugin_env.Append(CPPDEFINES=["AM_BUILDSYSTEM_STATIC_PLUGIN"])
        built = "src/gen/{}.{}.{}".format(name, platform, target)
        return plugin_env.StaticLibrary(built, plugin_env.SharedObject(built, path))

    env.Append(LIBS=[static_plugin_library(name, path) for name, path in static_plugins])

ext = {"windows": "dll", "linux": "so", "android": "so"}.get(platform)
# Every platform keeps one folder per architecture: the extension, the SDK shared library and the
# plugins of different archs must never overwrite each other (e.g. android arm64 vs x86_64).
bin_dir = "{}/bin/{}/{}".format(ADDON_DIR, platform, arch)
lib_stem = "{}.{}.{}.{}".format(PLUGIN_NAME, platform, target, arch)

if platform in ("macos", "ios"):
    framework = "{}/{}.framework".format(bin_dir, lib_stem)
    lib_path = "{}/{}".format(framework, lib_stem)
else:
    lib_path = "{}/{}.{}".format(bin_dir, lib_stem, ext)

if env["tests"] == "yes":
    # Plain C++17 host program: it does not link godot-cpp, but it links the SDK
    # (units such as coordinates.cpp call into it).
    test_env = Environment(
        CPPPATH=["src", "tests/unit", os.path.join(am_sdk_path, "include")],
        # Without the standard headers, doctest cannot print a pointer with recent versions of Visual Studio.
        CPPDEFINES=["AM_BUILDSYSTEM_SHARED", "DOCTEST_CONFIG_USE_STD_HEADERS"] + sdk_config_defines(platform, arch),
        LIBPATH=[sdk_lib_dir],
        LIBS=[sdk_lib_name] + (["pthread"] if platform == "linux" else []),
    )
    if is_msvc:
        test_env.Append(CXXFLAGS=["/std:c++20", "/EHsc"], CCFLAGS=["/MD"])
    else:
        test_env.Append(CXXFLAGS=["-std=c++20"])
    if env["coverage"] == "yes":
        # gcov instrumentation for gcovr; writes .gcno/.gcda next to the objects (git-ignored).
        test_env.Append(CCFLAGS=["--coverage"], LINKFLAGS=["--coverage"])
    # The SDK shared library is copied next to the executable and found through a relative rpath.
    if platform == "macos":
        test_env.Append(LINKFLAGS=["-Wl,-rpath,@loader_path"])
    elif platform in ("linux", "android"):
        test_env.Append(LINKFLAGS=["-Wl,-rpath,'$$ORIGIN'"])
    test_sources = Glob("tests/unit/*.cpp") + UNIT_TEST_SOURCES
    test_program = test_env.Program("tests/unit/bin/unit_tests", source=test_sources)
    test_sdk_copy = test_env.Command(
        "tests/unit/bin/" + sdk_shared_file(platform, sdk_lib_name),
        os.path.join(sdk_lib_dir, sdk_shared_file(platform, sdk_lib_name)),
        Copy("$TARGET", "$SOURCE"),
    )
    Depends(test_program, test_sdk_copy)

    def run_unit_tests(target, source, env):
        import subprocess

        result = subprocess.run([str(source[0])])
        if result.returncode != 0:
            print("Unit tests failed with exit code {}".format(result.returncode))
        return result.returncode

    run_tests = test_env.Command("tests/unit/bin/unit_tests.ran", test_program, run_unit_tests)
    test_env.AlwaysBuild(run_tests)
    # godot-cpp registers its library as a default target; drop it so only the tests build.
    Default(None)
    Default(run_tests)
else:
    library = env.SharedLibrary(lib_path, source=sources)

    def copy_sdk_libs(target, source, env):
        os.makedirs(bin_dir, exist_ok=True)
        if link_sdk_statically:
            return None
        # The SDK installs its engine, its plugins and the libraries the plugins need in one folder. They all sit next
        # to the binary: the service's plugin search path is the bin/<platform>/<arch> folder in the editor and the
        # executable folder in exports.
        for name in select_sdk_libraries(os.listdir(sdk_lib_dir), sdk_lib_name.endswith("_d")):
            copied = os.path.join(bin_dir, name)
            if os.path.lexists(copied):
                os.remove(copied)
            # Keeps libfoo.1.dylib -> libfoo.1.2.dylib as a link.
            shutil.copy(os.path.join(sdk_lib_dir, name), copied, follow_symlinks=False)
        return None

    def write_info_plist(target, source, env):
        write_ios_info_plist(framework, lib_stem, env["ios_min_version"])
        return None

    AddPostAction(library, copy_sdk_libs)
    if platform == "ios":
        AddPostAction(library, write_info_plist)
    # godot-cpp defines the "compiledb" alias (compile_commands.json at the repo root) for IDEs.
    Default(library, "compiledb")
