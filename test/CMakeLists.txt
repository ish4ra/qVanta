find_package(Qt6 REQUIRED COMPONENTS Test)

enable_testing(true)
add_custom_target(check COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure)

include_directories("../src")

set(testFiles
    testalgorithm.cpp
    testbittorrentpeeraddress.cpp
    testbittorrenttorrentdescriptor.cpp
    testbittorrenttrackerentry.cpp
    testconceptsexplicitlyconvertibleto.cpp
    testconceptsstringable.cpp
    testglobal.cpp
    testhttprequestparser.cpp
    testorderedset.cpp
    testpath.cpp
    testpeerfilter.cpp
    testutilsbytearray.cpp
    testutilscompare.cpp
    testutilsdatetime.cpp
    testutilsdict.cpp
    testutilsfs.cpp
    testutilsgzip.cpp
    testutilshashvalue.cpp
    testutilsio.cpp
    testutilsmisc.cpp
    testutilsnet.cpp
    testutilsnumber.cpp
    testutilsstring.cpp
    testutilsversion.cpp
)

foreach(testFile ${testFiles})
    get_filename_component(testFilename "${testFile}" NAME_WLE)

    add_executable("${testFilename}" "${testFile}")
    target_link_libraries("${testFilename}" PRIVATE Qt::Test qbt_base)
    add_test(NAME "${testFilename}" COMMAND "${testFilename}")

    add_dependencies(check "${testFilename}")
endforeach()

if (GUI)
    add_executable(testqvantathemeengine testqvantathemeengine.cpp)
    target_link_libraries(testqvantathemeengine PRIVATE Qt::Test qbt_base qbt_gui)
    if (WEBUI)
        target_link_libraries(testqvantathemeengine PRIVATE qbt_webui)
    endif()
    add_test(NAME testqvantathemeengine COMMAND testqvantathemeengine)
    set_tests_properties(testqvantathemeengine PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    add_dependencies(check testqvantathemeengine)

    add_executable(testprogramupdater testprogramupdater.cpp)
    target_link_libraries(testprogramupdater PRIVATE Qt::Test qbt_base qbt_gui)
    if (WEBUI)
        target_link_libraries(testprogramupdater PRIVATE qbt_webui)
    endif()
    add_test(NAME testprogramupdater COMMAND testprogramupdater)
    set_tests_properties(testprogramupdater PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    add_dependencies(check testprogramupdater)
endif()
