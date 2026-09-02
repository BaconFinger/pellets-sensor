*** Variables ***
${UART}                           sysbus.usart2
${PLATFORM}                       @${CURDIR}/../platforms/nucleo_f401re.repl
${ELF}                            @${CURDIR}/../../build/firmware/firmware/pellets_sensor_firmware.elf

*** Keywords ***
Create Machine
    Execute Command                  using sysbus
    Execute Command                  mach create "nucleo_f401re"
    Execute Command                  machine LoadPlatformDescription ${PLATFORM}
    Execute Command                  sysbus LoadELF ${ELF}

*** Test Cases ***
Should Boot And Announce Itself Over Uart
    [Documentation]                  Sanity check: the firmware boots and reaches main().
    [Tags]                           uart
    Create Machine

    Create Terminal Tester            ${UART}
    Start Emulation

    Wait For Line On Uart             pellets-sensor firmware booted

Should Report Temperature And Humidity From The Si7021 Sensor
    [Documentation]                  Sets the simulated Si7021's readings before boot and
    ...                              checks the firmware reads them back correctly over I2C
    ...                              and reports them over USART2, exercising the same
    ...                              app::Si7021 driver code path unit-tested in tests/.
    [Tags]                           uart  i2c  sensor
    Create Machine

    Execute Command                  sysbus.i2c1.si7021 Temperature 23.5
    Execute Command                  sysbus.i2c1.si7021 Humidity 47.0

    Create Terminal Tester            ${UART}
    Start Emulation

    Wait For Line On Uart             Temp: 23.5 C, Humidity: 47.0 %

Should Track Updated Sensor Readings On The Next Loop Iteration
    [Documentation]                  Changes the simulated readings mid-run and confirms the
    ...                              next measurement cycle picks up the new values.
    [Tags]                           uart  i2c  sensor
    Create Machine

    Execute Command                  sysbus.i2c1.si7021 Temperature 18.0
    Execute Command                  sysbus.i2c1.si7021 Humidity 60.0

    Create Terminal Tester            ${UART}
    Start Emulation

    Wait For Line On Uart             Temp: 18.0 C, Humidity: 60.0 %

    Execute Command                  sysbus.i2c1.si7021 Temperature 31.0
    Execute Command                  sysbus.i2c1.si7021 Humidity 20.0

    Wait For Line On Uart             Temp: 31.0 C, Humidity: 20.0 %
