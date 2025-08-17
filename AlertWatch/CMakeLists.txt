cmake_minimum_required (VERSION 3.5.1)

# Specify the C and C++ compilers and related tools
set(CMAKE_C_COMPILER "gcc-13" CACHE STRING "C compiler" FORCE)
set(CMAKE_CXX_COMPILER "g++-13" CACHE STRING "C++ compiler" FORCE)
set(CMAKE_AR "gcc-ar-13" CACHE STRING "Archiver" FORCE)
set(CMAKE_RANLIB "gcc-ranlib-13" CACHE STRING "Ranlib" FORCE)


if (VST_ALERT_NUC)
	set (CMAKE_CXX_STANDARD 23)
elseif (VST_ALERT_PERSEE)
	# The Persee just doesn't like to run code
elseif (VST_ALERT_PERSEE_PLUS)
	set (CMAKE_CXX_STANDARD 23)
else ()
	message (FATAL_ERROR "Must select a platform (VST_ALERT_NUC, VST_ALERT_PERSEE, or VST_ALERT_PERSEE_PLUS)")
endif ()

project (AlertWatch)

find_package (Qt5Core REQUIRED)
find_package (Qt5Network REQUIRED)
find_package (Qt5Xml REQUIRED)

set (CMAKE_AUTOMOC ON)
set (CMAKE_INCLUDE_CURRENT_DIR ON)

add_executable (AlertWatch src/main.cpp)

target_include_directories (AlertWatch SYSTEM PUBLIC
3rdparty
tracy
libstdcxx
)

target_include_directories (AlertWatch PUBLIC
include
src
)

#target_compile_options (AlertWatch PUBLIC
#-std=c++1z
#)

target_link_libraries (AlertWatch PUBLIC 
Qt5::Core 
Qt5::Network 
Qt5::Xml
m
dl
pthread
sodium
)


if (TRACY_ENABLE)
	add_definitions (-DTRACY_ENABLE=1)
endif ()

if (VST_ALERT_NUC)
	target_sources (AlertWatch PUBLIC
	src/microphone-kinect.cpp
	src/speaker.cpp
	src/platform-nuc.cpp
	)
	
	target_link_libraries (AlertWatch PUBLIC
	curl
	openal
	)
elseif (VST_ALERT_PERSEE)
	target_sources (AlertWatch PUBLIC
	src/microphone-persee.cpp
	src/platform-persee.cpp
	)
	
	target_compile_options (AlertWatch PUBLIC
	-Wno-psabi
	-std=c++1z
	)
	
	target_link_libraries (AlertWatch PUBLIC
	-L/home/ubuntu/eclipse-workspace/VirtuAlertOrbbec/assets/arm
	-lcurl
	-lcrypto
	-lssl
	)
elseif (VST_ALERT_PERSEE_PLUS)
	target_sources (AlertWatch PUBLIC
	src/microphone-persee-plus.cpp
	src/platform-persee-plus.cpp
	)
	
	target_link_libraries (AlertWatch PUBLIC
	curl
	)
endif ()

target_sources (AlertWatch PUBLIC
3rdparty/sqlite3/sqlite3.c
src/api-key.cpp
src/api-key-notifications.cpp
src/audio_player.cpp
src/auto_reboot.cpp
src/auto_wifi.cpp
src/chromium-subprocess.cpp
src/cloud-config.cpp
src/config-server.cpp
src/CurlEasy.cpp
src/CurlMulti.cpp
src/database.cpp
src/delta-downloader.cpp
src/delta-filter.cpp
src/dynamic-settings.cpp
src/error-codes.cpp
src/expiring-file.cpp
src/fsck.cpp
src/hang-checker.cpp
src/health-check.cpp
src/heartbeat.cpp
src/heartbeat-virtualert.cpp
src/histogram.cpp
src/http_request.cpp
src/install-hook.cpp
src/io-thread.cpp
src/json-utils.cpp
src/last-run-file.cpp
src/log-deleter.cpp
src/logger.cpp
src/network.cpp
src/nonce.cpp
src/persistent-metrics.cpp
src/ping-server.cpp
src/self_ping.cpp
src/single_instance_lock.cpp
src/state-machine.cpp
src/sub_commands/test_curl.cpp
src/system_control/install_certs.cpp
src/system-info.cpp
src/system-updates.cpp
src/time_zone.cpp
src/timeout.cpp
src/timeout-curl.cpp
src/updater.cpp
src/updater_state_machine.cpp
src/utils.cpp
src/usb_monitor.cpp
src/watchdog-config.cpp
src/watchdog.cpp
src/wifi-config.cpp
src/wifi-manager.cpp
src/hw_watchdog.cpp
src/video-call-diagnostic.cpp
tracy/TracyClient.cpp

# I think these have to be here so that CMake can run MOC on them.
# Normally headers wouldn't go in here since they aren't source code.

include/CurlEasy.h
include/CurlMulti.h
include/ping-server.h
include/timeout.h
include/timeout-curl.h
include/usb_monitor.h
include/watchdog.h
include/hw_watchdog.h
include/wifi-manager.h
)
