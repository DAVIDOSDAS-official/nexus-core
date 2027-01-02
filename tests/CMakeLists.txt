find_package(GTest REQUIRED)

add_executable(component_test
    unit/component_test.cpp
    unit/capability_test.cpp
    unit/resolver_test.cpp
    unit/dependency_graph_test.cpp
    unit/control_file_test.cpp
    unit/dependency_expression_test.cpp
    unit/dpkg_source_test.cpp
    unit/version_test.cpp
    unit/conflict_detector_test.cpp
    unit/solver_test.cpp
    unit/architecture_test.cpp
    unit/profile_test.cpp
    unit/apt_source_test.cpp
    unit/hardware_test.cpp
    unit/encryption_test.cpp
    unit/secure_boot_test.cpp
    unit/removal_test.cpp
    unit/transaction_test.cpp
    unit/options_test.cpp
    unit/alias_test.cpp
    unit/diagnosis_test.cpp
    unit/composition_test.cpp
    unit/source_test.cpp
    unit/flatpak_test.cpp
    unit/size_test.cpp
    unit/pacman_test.cpp
    unit/hostile_test.cpp
    unit/container_test.cpp
    unit/process_test.cpp
    unit/services_test.cpp
    unit/snap_test.cpp
    unit/nix_test.cpp
    unit/vpn_test.cpp
    unit/portage_test.cpp
    unit/interrupted_test.cpp
    unit/protection_test.cpp
    unit/transaction_log_test.cpp
    unit/rpm_version_test.cpp
    unit/xml_test.cpp
    unit/rpm_source_test.cpp
    unit/network_firmware_test.cpp
    unit/rpm_repo_test.cpp
    unit/rpm_database_test.cpp
    unit/plan_check_test.cpp
    unit/gamecheck_test.cpp
    unit/language_test.cpp
    unit/update_test.cpp
    unit/flatpak_permissions_test.cpp
    unit/catalogue_test.cpp
    unit/dualboot_test.cpp
    unit/server_test.cpp
    unit/specs_test.cpp
    unit/clock_test.cpp
    unit/suggest_test.cpp
    unit/vpn_check_test.cpp
    unit/cyber_test.cpp
    unit/dev_test.cpp
    unit/rollback_test.cpp
    unit/gaming_test.cpp
    unit/security_audit_test.cpp
    unit/firewall_state_test.cpp
    unit/pins_test.cpp
    unit/site_copy_test.cpp
    unit/plan_apply_test.cpp
    unit/add_on_choices_test.cpp
    unit/checked_plan_size_test.cpp
    unit/leftovers_test.cpp
    unit/add_on_record_test.cpp
    unit/root_fstab_test.cpp
    unit/scene_theme_test.cpp
)

# add_on_choices_test reads the real profiles and aliases (0.2.18).
target_compile_definitions(component_test PRIVATE NEXUS_SOURCE_DIR="${PROJECT_SOURCE_DIR}")

target_link_libraries(component_test
    PRIVATE
        nexus_core
        nexus_system
        nexus_hardware
        GTest::gtest_main
)

include(GoogleTest)

gtest_discover_tests(component_test)

# Odd input for every text parser (0.1.87). A quick pass here; longer,
# and with the sanitizers on, in the Tests workflow.
add_executable(parser_fuzz fuzz/parser_fuzz.cpp)
target_link_libraries(parser_fuzz PRIVATE nexus_core nexus_system nexus_hardware)
add_test(NAME ParserFuzz COMMAND parser_fuzz)
set_tests_properties(ParserFuzz PROPERTIES TIMEOUT 600)

# rsync, parted, the readable prompt, Spectacle's defaults and KDE
# Partition Manager stay in the image (0.2.15, the Acer).
add_test(NAME EverydayTools
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/everyday-tools-check.sh ${PROJECT_SOURCE_DIR})
add_test(NAME EverydayToolsSelfTest
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/everyday-tools-check.sh --self-test ${PROJECT_SOURCE_DIR})
# Power & Battery in the panel of new accounts with a battery (0.2.43).
add_test(NAME BatteryInPanel
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/battery-in-panel-check.sh ${PROJECT_SOURCE_DIR})
# fastfetch shows Nexus-CORE's logo and name, not Fedora's (0.2.22).
add_test(NAME Fastfetch
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/fastfetch-check.sh ${PROJECT_SOURCE_DIR})
add_test(NAME FastfetchSelfTest
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/fastfetch-check.sh --self-test ${PROJECT_SOURCE_DIR})
# nexus specs shows image/fastfetch/nexus-logo.txt, character for
# character, in fastfetch's colours (0.2.26, the Acer).
add_test(NAME SpecsLogo
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/specs-logo-check.sh $<TARGET_FILE:nexus>
                 ${PROJECT_SOURCE_DIR}/image/fastfetch/nexus-logo.txt)
add_test(NAME SpecsLogoSelfTest
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/specs-logo-check.sh --self-test $<TARGET_FILE:nexus>
                 ${PROJECT_SOURCE_DIR}/image/fastfetch/nexus-logo.txt)
set_tests_properties(SpecsLogo SpecsLogoSelfTest PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
# Every "see: nexus ..." / "try: nexus ..." hint names a real command
# (0.2.26).
add_test(NAME HintsNameRealCommands
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/hints-name-real-commands.sh ${PROJECT_SOURCE_DIR})
add_test(NAME HintsNameRealCommandsSelfTest
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/hints-name-real-commands.sh --self-test ${PROJECT_SOURCE_DIR})
# -y is the same as --yes, and nexus --help names both (0.2.17).
add_test(NAME YesShortFlag
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/yes-short-flag-check.sh $<TARGET_FILE:nexus>
                 ${PROJECT_SOURCE_DIR}/components/profiles)
set_tests_properties(YesShortFlag PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300)
# On the image, install and setup count and size rpm-ostree's checked
# list, not Nexus's own plan (0.2.24, the Acer: 168 packages and 141 MB
# said, 14 and 19.6 MB layered).
add_test(NAME SetupSummaryFromCheckedPlan
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/setup-summary-check.sh ${PROJECT_SOURCE_DIR})

# The prompt is set only for interactive bash with a default PS1.
add_test(NAME Prompt
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/prompt-check.sh ${PROJECT_SOURCE_DIR}/image/prompt/nexus-prompt.sh)

# Count Me is off in every repository folder, on Fedora 44 and Fedora
# 45 layouts, and the build fails if it survives (0.2.27, the Fedora 45
# move: the .repo files left /etc/yum.repos.d).
add_test(NAME CountMeOffBothRepoFolders
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/countme-check.sh ${PROJECT_SOURCE_DIR})

# The Nexus signing rule is merged into Fedora's container policy on
# Fedora 44 (/etc) and Fedora 45 (/usr/share) layouts and written to
# /etc/containers/policy.json (0.2.27, the Fedora 45 move).
add_test(NAME SigningPolicyMergedOnBothLayouts
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/merge-policy-check.sh ${PROJECT_SOURCE_DIR})

# The installer ticks "Encrypt my data" by default: build-installer.sh
# patches the ISO's own storage.glade, adding one line, and stops on
# anything it does not recognise (0.2.28, Preview 5 installer plan).
add_test(NAME InstallerEncryptMyDataTicked
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/installer-encrypt-default-check.sh ${PROJECT_SOURCE_DIR})

# The installer's install entries get show_status=error and
# inst.pauseatsummary (it waits for "Begin Installation"); the
# troubleshooting entries are left alone (0.2.28, Preview 5 installer plan).
add_test(NAME InstallerBootOptions
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/installer-boot-options-check.sh ${PROJECT_SOURCE_DIR})

# A localhost (VM test) ISO leaves out only the signed-updates %post;
# a published one must name its image there (0.2.29, the local build
# that refused on 7 Dec).
add_test(NAME InstallerConfigFilledForLocalAndPublished
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/installer-render-config-check.sh ${PROJECT_SOURCE_DIR})

# Fedora 45 keeps its repo files in /usr/share/dnf5/repos.d; the ISO
# builder reads only /etc/yum.repos.d, so it gets a helper image with
# copies there (0.2.30, "There are no enabled repositories", 7 Dec).
add_test(NAME InstallerBuilderFindsFedora45Repos
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/installer-builder-repos-check.sh ${PROJECT_SOURCE_DIR})

# A failed builder stops build-installer.sh with an error instead of
# leaving it waiting on the terminal (0.2.30, the hang of 7 Dec).
add_test(NAME InstallerBuildStopsWhenBuilderFails
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/installer-builder-exit-check.sh ${PROJECT_SOURCE_DIR})
set_tests_properties(InstallerBuildStopsWhenBuilderFails PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300)

# image/promote.sh moves no tag before the registry hands over every
# part of the image, several rounds in a row (0.2.45: "blob unknown" on
# machines that updated right after a release). A pretend registry.
add_test(NAME ReleaseWaitsForEveryPart
         COMMAND python3 ${PROJECT_SOURCE_DIR}/tests/release-blobs-check.py ${PROJECT_SOURCE_DIR})

# image/build.sh prunes old nameless builds after a build that
# finished, and keeps the cache after one that failed (0.2.36, about
# 40 GB of old builds filled the disk, 17 Dec). The ISO build's pruning
# of both storages is case 10 of InstallerBuildStopsWhenBuilderFails.
add_test(NAME ImageBuildPrunesOldBuilds
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/image-build-prune-check.sh ${PROJECT_SOURCE_DIR})

# image/build.sh removes its own unfinished build containers when it
# ends, fails or is stopped, never anybody else's, and warns below
# 25 GB free (0.2.41: 136 leftovers kept 50 GB of old images alive).
add_test(NAME ImageBuildRemovesOnlyItsOwnLeftovers
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/image-build-leftovers-check.sh ${PROJECT_SOURCE_DIR})

# The builder container gets its own AppArmor profile only where the
# host enforces bwrap-userns-restrict, and the profile keeps bwrap's
# children in it (0.2.31, "mount: /run/osbuild/tree/dev: permission
# denied" on Pop!_OS 26.04, 7 Dec).
add_test(NAME InstallerBuilderAppArmorOnlyWhereBwrapIsRestricted
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/installer-builder-apparmor-check.sh ${PROJECT_SOURCE_DIR})

# The installer moves btrfs options off the / line to rootflags= and
# comments the line out; xfs and no / line are left alone (0.2.32,
# systemd-remount-fs failed on the first F45 install, 7 Dec).
add_test(NAME InstallerMovesRootOptionsToKernelArgs
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/installer-root-fstab-check.sh ${PROJECT_SOURCE_DIR})

# nexus doctor names a network card with no driver and the firmware
# file the kernel asked for (0.2.14, the Acer).
add_test(NAME DoctorNetworkCard
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/doctor-network-card-check.sh $<TARGET_FILE:nexus>)

# The image carries Wi-Fi, graphics and sound firmware, and the build
# checks each arrived (0.2.13, the Acer: an AX211 with no Wi-Fi).
add_test(NAME FirmwareInImage
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/firmware-in-image-check.sh ${PROJECT_SOURCE_DIR}/image/Containerfile)
add_test(NAME FirmwareInImageSelfTest
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/firmware-in-image-check.sh --self-test ${PROJECT_SOURCE_DIR}/image/Containerfile)

# A repository whose package list dnf has not downloaded is named, and
# what is only there is not called unavailable (0.2.12, the Acer).
add_test(NAME SetupMissingLists
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/setup-missing-lists-check.sh $<TARGET_FILE:nexus>)
set_tests_properties(SetupMissingLists PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)

# Nothing changes without --apply: every command that can change the
# system, and every command that only reads, run without it (0.1.87).
# With strace installed it sees every program started and every file
# written, anywhere; without, a reduced check, and it says which it was
# (0.1.88). The self-test breaks the rule in twelve ways and requires
# the test to notice.
add_test(NAME NoApplyChangesNothing
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/no-apply-changes-nothing.sh $<TARGET_FILE:nexus>)
# RUN_SERIAL: it watches folders for changes, so nothing else may be
# running (ServerBackup, as root, writes to the very folders it watches).
set_tests_properties(NoApplyChangesNothing PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1800 RUN_SERIAL TRUE)
add_test(NAME NoApplySelfTest
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/no-apply-changes-nothing.sh --self-test)
set_tests_properties(NoApplySelfTest PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 600 RUN_SERIAL TRUE)
add_test(NAME NoApplyTraceRules
         COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/no-apply-trace-rules.sh)
set_tests_properties(NoApplyTraceRules PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 60)

# Server backup and removal through every way they can go wrong
# (0.1.88). Needs root and a throwaway machine, so it is skipped unless
# run as root with NEXUS_TEST_ALLOW_ROOT=1; the Tests workflow does.
add_test(NAME ServerBackup
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/server-backup-check.sh $<TARGET_FILE:nexus>)
set_tests_properties(ServerBackup PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 600 RUN_SERIAL TRUE)

# `nexus update` against a registry that offers an older signed build,
# or whose tag moves between the check and the download (0.1.95,
# round-4 audit M5 and L9). Root and a throwaway machine, like
# ServerBackup: it makes /run/ostree-booted for the time it runs.
add_test(NAME UpdateTrust
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/update-trust-check.sh $<TARGET_FILE:nexus>)
set_tests_properties(UpdateTrust PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300 RUN_SERIAL TRUE)

# The signing key's guard (0.2.2, ledger item 2): signing stops when the
# "release" environment has no required reviewer, and the key is used
# only in that environment, after that check. Reads files only.
add_test(NAME ReleaseGuard
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/release-guard-check.sh ${PROJECT_SOURCE_DIR})
set_tests_properties(ReleaseGuard PROPERTIES TIMEOUT 120)

# `nexus history` and `nexus doctor` say which log a row came from, and
# a line a person wrote into their own log is never the machine's
# history (0.2.0, ledger I3). Reads only; a made-up home folder.
add_test(NAME HistoryLabels
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/history-labels-check.sh $<TARGET_FILE:nexus>)
set_tests_properties(HistoryLabels PROPERTIES TIMEOUT 300)

# The nexus that was just built is hardened the way CMakeLists.txt asks:
# read from the program, not from the flags (0.1.87; 0.1.88 for the
# protections beyond the first five). What is expected is what this
# build asked for AND this compiler can show: FORTIFY needs an
# optimised build, CET and the stack-clash probes are x86-64, the
# assertion handler is visible from GCC 13. Skipped, and said so,
# where readelf is not installed.
if(NEXUS_HARDENING)
    set(NEXUS_HARDENING_EXPECT "")
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        if(NOT CMAKE_CXX_COMPILER_VERSION VERSION_LESS 13)
            list(APPEND NEXUS_HARDENING_EXPECT "--expect=assertions")
        endif()
        if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$")
            if(NEXUS_HAS_CF_PROTECTION)
                list(APPEND NEXUS_HARDENING_EXPECT "--expect=cet")
            endif()
            if(NEXUS_HAS_STACK_CLASH)
                list(APPEND NEXUS_HARDENING_EXPECT "--expect=stack-clash")
            endif()
        endif()
    endif()
    add_test(NAME Hardening
             COMMAND bash ${PROJECT_SOURCE_DIR}/tools/check-hardening.sh
                     ${NEXUS_HARDENING_EXPECT}
                     "$<$<CONFIG:Release,RelWithDebInfo,MinSizeRel>:--expect=fortify>"
                     $<TARGET_FILE:nexus>)
    set_tests_properties(Hardening PROPERTIES SKIP_RETURN_CODE 77)
endif()

# The checker itself: it must fail a program with any one protection
# taken away (0.1.88). Needs a compiler and python3; x86-64 only.
add_test(NAME HardeningCheckSelfTest
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/check-hardening-selftest.sh ${CMAKE_CXX_COMPILER})
set_tests_properties(HardeningCheckSelfTest PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300)

# No value joined into a shell command without shellQuote (0.1.84).
find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME ShellQuoting
             COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/check-shell-quoting.py ${PROJECT_SOURCE_DIR})
    # curl stays on https; Firefox and NetworkManager privacy files
    # are valid (0.1.86).
    add_test(NAME NetworkHygiene
             COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/check-network-hygiene.py ${PROJECT_SOURCE_DIR})
endif()

# The live wallpaper engine names no theme and takes no code from one
# (0.2.38). The second one breaks a copy and must notice.
add_test(NAME SceneEngine
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/scene-engine-check.sh ${PROJECT_SOURCE_DIR})
add_test(NAME SceneEngineSelfTest
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/scene-engine-check.sh ${PROJECT_SOURCE_DIR} --self-test)

# 0.2.4: nexus help names every command nexus accepts.
add_test(NAME HelpListsEveryCommand
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/help-lists-every-command.sh
                 ${PROJECT_SOURCE_DIR}/cli/src/main.cpp
                 ${PROJECT_SOURCE_DIR}/cli/src/guide.cpp)

# A log written by this nexus reads the same in nexus 0.2.25, whose
# reader is kept unchanged in tests/legacy/0.2.25 (0.2.26: setup's record
# gained Add-ons lines, and after a rollback 0.2.25 reads the same /var).
# Built without nexus_system: the old reader and today's would clash.
add_executable(read_log_0_2_25
    legacy/read_log_0_2_25.cpp
    legacy/0.2.25/transaction_log.cpp
    ${PROJECT_SOURCE_DIR}/system/src/control_file.cpp)
target_include_directories(read_log_0_2_25 BEFORE PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/legacy/0.2.25/include
    ${PROJECT_SOURCE_DIR}/system/include)
add_executable(write_log_current legacy/write_log_current.cpp)
target_link_libraries(write_log_current PRIVATE nexus_system)
add_test(NAME LogReadByNexus0225
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/log-read-by-0.2.25-check.sh
                 $<TARGET_FILE:write_log_current> $<TARGET_FILE:read_log_0_2_25>)

# HANDOFF.md names the version in CMakeLists.txt and stays at or under
# 200 lines (patch 185).
add_test(NAME HandoffIsCurrentAndShort
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/handoff-check.sh ${PROJECT_SOURCE_DIR})
add_test(NAME HandoffCheckSelfTest
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/handoff-check.sh --self-test ${PROJECT_SOURCE_DIR})

# A package named with --require, --prefer or Requires-Exactly is taken
# or refused, also through an alias; base goes under every image
# (0.2.46, outside review).
add_test(NAME ChoicesAreObeyedOrRefused
         COMMAND bash ${PROJECT_SOURCE_DIR}/tests/solve-choices-check.sh $<TARGET_FILE:nexus>)
set_tests_properties(ChoicesAreObeyedOrRefused PROPERTIES TIMEOUT 120)
