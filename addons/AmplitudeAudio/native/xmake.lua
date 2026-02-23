-- Copyright (c) 2025-present Sparky Studios. All rights reserved.
--
-- Licensed under the Apache License, Version 2.0 (the "License");
-- you may not use this file except in compliance with the License.
-- You may obtain a copy of the License at
--
--     http://www.apache.org/licenses/LICENSE-2.0
--
-- Unless required by applicable law or agreed to in writing, software
-- distributed under the License is distributed on an "AS IS" BASIS,
-- WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
-- See the License for the specific language governing permissions and
-- limitations under the License.

-- Project definition
set_project("AmplitudeGodotIntegration")
set_version("0.1.0")
set_license("Apache-2.0")
set_languages("c++20")
set_description("The official Amplitude plugin for resampling audio using libsamplerate.")
set_xmakever("3.0.0")

add_rules("mode.debug", "mode.release", "mode.coverage")
add_rules("plugin.compile_commands.autoupdate")

add_repositories("repo xmake/repo", { rootdir = os.scriptdir() })

-- Dependencies
add_requires("amplitudeaudiosdk fix/release-stabilization")
add_requires("godotcpp4", { configs = { debug = is_mode("debug") } })

-- Thread support for UNIX platforms
if is_plat("macosx") or is_plat("iphoneos") or is_plat("linux") or is_plat("android") then
  add_syslinks("pthread", "dl")
end

-- Apply debug/release specific defines
if is_mode("release") then
  add_defines("AM_NO_MEMORY_STATS", "AM_NO_ASSERTS", { public = true })
end

target("AmplitudeGodotIntegration")
  set_kind("shared")
  set_default(true)
  set_basename("amplitudeaudio")
  set_prefixname("lib")
  set_suffixname(".$(plat).$(arch).$(mode)")
  set_installdir("$(projectdir)/dist")

  -- Ensure consistent runtime library
  if is_plat("windows") then
    set_runtimes(is_mode("debug") and "MDd" or "MD")
  end

  add_packages("amplitudeaudiosdk", "godotcpp4")

  -- Include paths
  add_includedirs("$(projectdir)", { public = false })
  add_includedirs("$(projectdir)/src", { public = false })

  add_files("src/**.cpp")

  -- INSTALLATION
  -- ----------------------------------------

  add_headerfiles("$(projectdir)/include/(**.h)")
target_end()
