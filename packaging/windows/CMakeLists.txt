# SPDX-FileCopyrightText: 2026 Sigmastone OÜ
# SPDX-License-Identifier: Apache-2.0

# The custom actions the MSI carries in its Binary table (see uninstall-actions.cpp). Not
# installed: build-msi.ps1 hands the DLL to WiX. The C runtime is linked statically, because
# Windows Installer loads the DLL from a temporary directory where no runtime sits beside it.
add_library(uninstall-actions MODULE uninstall-actions.cpp)
target_link_libraries(uninstall-actions PRIVATE msi advapi32)
set_target_properties(uninstall-actions PROPERTIES
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    AUTOMOC OFF
    AUTOUIC OFF
    AUTORCC OFF)
target_compile_definitions(uninstall-actions PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN)
if(MSVC)
    target_compile_options(uninstall-actions PRIVATE /W4 /permissive- /utf-8)
endif()
