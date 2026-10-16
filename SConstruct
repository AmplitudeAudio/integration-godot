#!/usr/bin/env python
import os
import shutil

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


env = SConscript("godot-cpp/SConstruct")

opts = Variables([], ARGUMENTS)
opts.Add("am_sdk_path", "Path to an installed Amplitude Audio SDK", os.environ.get("AM_SDK_PATH", ""))
opts.Add(EnumVariable("tests", "Build the unit-test program instead of the extension", "no", ["yes", "no"]))
opts.Update(env)
Help(opts.GenerateHelpText(env))

am_sdk_path = env["am_sdk_path"]
if not am_sdk_path:
    print("AM_SDK_PATH is not set; point it to an installed Amplitude SDK")
    Exit(1)

platform = env["platform"]
arch = env["arch"]
target = env["target"]

try:
    sdk_dir = sdk_platform_dir(platform, arch)
except ValueError as e:
    print(e)
    Exit(1)

sdk_lib_dir = os.path.join(am_sdk_path, "lib", sdk_dir, "shared")
sdk_lib_name = "Amplitude" if target == "template_release" else "Amplitude_d"

env.Append(CPPPATH=["src/", os.path.join(am_sdk_path, "include")])
env.Append(CPPDEFINES=["AM_BUILDSYSTEM_SHARED"])
env.Append(CPPDEFINES=sdk_config_defines(platform, arch, bool(env.get("use_llvm"))))
if target == "template_release":
    env.Append(CPPDEFINES=["AM_NO_ASSERTS", "AM_NO_MEMORY_STATS"])
env.Append(LIBPATH=[sdk_lib_dir])
env.Append(LIBS=[sdk_lib_name])

# The SDK headers use C++20 (std::span); godot-cpp defaults to C++17 and the last -std wins.
env.Append(CXXFLAGS=["/std:c++20" if platform == "windows" else "-std=c++20"])

if platform == "windows":
    # The SDK is built against the dynamic CRT.
    env.Append(CCFLAGS=["/MD"])
elif platform in ("macos", "ios"):
    # @loader_path/.. covers the editor layout (framework next to the SDK dylib);
    # @loader_path covers exported apps, where Godot copies dependencies into the framework.
    env.Append(LINKFLAGS=["-Wl,-rpath,@loader_path", "-Wl,-rpath,@loader_path/.."])
elif platform in ("linux", "android"):
    env.Append(LINKFLAGS=["-Wl,-rpath,'$$ORIGIN'"])


def collect_sources():
    globs = ["src/*.cpp", "src/core/*.cpp", "src/io/*.cpp", "src/runtime/*.cpp", "src/scene/*.cpp"]
    excluded = {os.path.normpath(p) for p in LEGACY_EXCLUDE}
    found = []
    for pattern in globs:
        for node in Glob(pattern):
            if os.path.normpath(str(node)) not in excluded:
                found.append(node)
    return found


sources = collect_sources()

ext = {"windows": "dll", "linux": "so", "android": "so"}.get(platform)
bin_dir = "{}/bin/{}".format(ADDON_DIR, platform)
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
        CXXFLAGS=["-std=c++17"],
        CPPPATH=["src", "tests/unit", os.path.join(am_sdk_path, "include")],
        CPPDEFINES=["AM_BUILDSYSTEM_SHARED"] + sdk_config_defines(platform, arch),
        LIBPATH=[sdk_lib_dir],
        LIBS=["Amplitude_d"] + (["pthread"] if platform == "linux" else []),
    )
    if platform in ("macos", "ios", "linux", "android"):
        test_env.Append(LINKFLAGS=["-Wl,-rpath," + os.path.abspath(sdk_lib_dir)])
    test_sources = Glob("tests/unit/*.cpp") + UNIT_TEST_SOURCES
    test_program = test_env.Program("tests/unit/bin/unit_tests", source=test_sources)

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
        ext_sdk = {"windows": "dll", "linux": "so", "android": "so"}.get(platform, "dylib")
        prefix = "" if platform == "windows" else "lib"
        sdk_file = os.path.join(sdk_lib_dir, "{}{}.{}".format(prefix, sdk_lib_name, ext_sdk))
        shutil.copy(sdk_file, bin_dir)
        plugins_dir = os.path.join(am_sdk_path, "lib", sdk_dir, "plugins")
        if os.path.isdir(plugins_dir):
            shutil.copytree(plugins_dir, os.path.join(bin_dir, "plugins"), dirs_exist_ok=True)
        return None

    AddPostAction(library, copy_sdk_libs)
    Default(library)
