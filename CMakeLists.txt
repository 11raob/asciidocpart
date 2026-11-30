cmake_minimum_required(VERSION 3.20)
project(asciidocpart VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ECM 6.3 REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
include(FeatureSummary)

find_package(Qt6 6.7 REQUIRED COMPONENTS Widgets)
find_package(KF6 6.3 REQUIRED COMPONENTS Parts)

add_subdirectory(src)
install(FILES mime/asciidocpart.xml DESTINATION ${KDE_INSTALL_MIMEDIR})
feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
