add_executable(manual_test manual/main.cpp)
target_link_libraries(manual_test PRIVATE ${PROJECT_NAME})
add_executable(usb_read_test usb_read_test.cpp)
target_link_libraries(usb_read_test PRIVATE libavm-emon)

if(WIN32)
  add_executable(usb_transport_test usb_transport_test.cpp ../src/Transport.cpp
                                    ../src/Frame.cpp ../src/Crc.cpp)
  target_include_directories(usb_transport_test PRIVATE ../include ../src)
  target_link_libraries(usb_transport_test PRIVATE Qt6::Core Qt6::SerialPort)
endif()
