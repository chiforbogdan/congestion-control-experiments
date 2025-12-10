cmake_minimum_required(VERSION 3.10)
project(ns3-rmcat CXX)

# Check if we are being built as part of ns-3 or standalone (not really supported standalone usually)
# But usually this file is included by ns-3's build system.

# Define the module
build_lib(
    LIBNAME ns3-rmcat
    SOURCE_FILES
        model/apps/rmcat-sender.cc
        model/apps/rmcat-receiver.cc
        model/apps/rtp-header.cc
        model/syncodecs/syncodecs.cc
        model/syncodecs/traces-reader.cc
        model/congestion-control/sender-based-controller.cc
        model/congestion-control/dummy-controller.cc
        model/congestion-control/nada-controller.cc
        model/topo/topo.cc
    HEADER_FILES
        model/apps/rmcat-constants.h
        model/apps/rmcat-sender.h
        model/apps/rmcat-receiver.h
        model/apps/rtp-header.h
        model/syncodecs/syncodecs.h
        model/syncodecs/traces-reader.h
        model/congestion-control/sender-based-controller.h
        model/congestion-control/dummy-controller.h
        model/congestion-control/nada-controller.h
        model/topo/topo.h
    LIBRARIES_TO_LINK
        ${libwifi}
        ${libpoint-to-point}
        ${libapplications}
        ${libinternet-apps}
)
