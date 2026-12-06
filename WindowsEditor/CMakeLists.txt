add_executable(PlayerPRO2026 WIN32 DigitalEditor.c CellText.h SongOps.h SampleOps.h SampleEditor.h)
target_include_directories(PlayerPRO2026 PRIVATE ${CMAKE_SOURCE_DIR}/MADDriver.source)
target_link_libraries(PlayerPRO2026 PRIVATE PlayerPROCore comdlg32 user32 gdi32)

add_executable(IntegrationSmoke IntegrationSmoke.c CellText.h SongOps.h SampleOps.h)
target_include_directories(IntegrationSmoke PRIVATE ${CMAKE_SOURCE_DIR}/MADDriver.source)
target_link_libraries(IntegrationSmoke PRIVATE PlayerPROCore)
