cmake_minimum_required(VERSION 3.20)
project(group09_project_EE2010)

set(CMAKE_CXX_STANDARD 14)
SET(CMAKE_INCLUDE_PATH ${CMAKE_INCLUDE_PATH} "C:/Program Files/boost/boost_1_68_0")
SET(CMAKE_LIBRARY_PATH ${CMAKE_LIBRARY_PATH} "C:/Program Files/boost/boost_1_68_0/libs")

# Each .h/.cpp pair is added here as we created it (a listed file that doesn't exist = CMake error)
set(SOURCES
        main.cpp
        Exceptions.h
        TimeWindow.h TimeWindow.cpp
        UsageReading.h UsageReading.cpp
        DailyUsage.h DailyUsage.cpp
        UsageDataSet.h UsageDataSet.cpp
        CSVUsageReader.h CSVUsageReader.cpp
        TimeBand.h TimeBand.cpp
        TariffResult.h TariffResult.cpp
        Tariff.h Tariff.cpp
        FlatTariff.h FlatTariff.cpp
        TimeUseTariff.h TimeUseTariff.cpp
        EconomyTariff.h EconomyTariff.cpp
        TariffComparison.h TariffComparison.cpp
        LoadShiftScenario.h LoadShiftScenario.cpp
        SystemUI.h SystemUI.cpp



)

add_executable(group09_project_EE2010 ${SOURCES})

include_directories(.)

find_package(Boost 1.68.0)

if(Boost_FOUND)
    message(STATUS "Boost_INCLUDE_DIRS: ${Boost_INCLUDE_DIRS}")
    message(STATUS "Boost_LIBRARIES: ${Boost_LIBRARIES}")
    message(STATUS "Boost_VERSION: ${Boost_VERSION}")
    include_directories(${Boost_INCLUDE_DIRS})
endif()

add_executable(BoostTest ${SOURCES}
)

if(Boost_FOUND)
    target_link_libraries(BoostTest ${Boost_LIBRARIES})
endif()

#add_executable(Demo demo_main.cpp
#        TimeWindow.cpp UsageReading.cpp DailyUsage.cpp UsageDataSet.cpp CSVUsageReader.cpp
#        TimeBand.cpp TariffResult.cpp Tariff.cpp FlatTariff.cpp TimeUseTariff.cpp
#        EconomyTariff.cpp TariffComparison.cpp LoadShiftScenario.cpp SystemUI.cpp)