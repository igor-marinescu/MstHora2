# MstHora2

MstHora2 - the second improved version of the MstHora project (digital watch based on Raspberry Pi Pico).

## r_pico_lib

`r_pico_lib` is used as library and added as submodule:

```bash
git submodule add "git@github.com:igor-marinescu/r_pico_lib.git" lib/r_pico_lib
git commit -m "Adding r_pico_lib as submodule"
git push
```

## CLI/Logging

There are two CLI/Logging options UART or USB (pico_stdio_usb):

### USB

How to select it:

```
cmake -B build -DIO_INTERFACE=USB     # USB CDC (pico_stdio_usb)
cmake -B build -DIO_INTERFACE=UART    # your uart_drv (the default)
```

CMake remembers the value in its cache, so it stays set until you pass the other one. You can also change the default in CMakeLists.txt, but that only takes effect on a fresh build directory.

Differences in USB mode

- Startup messages are lost if no terminal has the COM port open yet, such as the "Hello world" line. If you want the board to wait for the PC at startup, CMakeLists.txt has a commented-out line for PICO_STDIO_USB_CONNECT_WAIT_TIMEOUT_MS; uncomment it to wait up to that many milliseconds.
- Output can briefly block. uart_drv puts output into a 64 KB buffer and never waits. USB stdio can wait a short time when its buffer is full, but only while the PC is connected. Very large bursts, like a long memdump, are therefore paced by the PC instead of being dropped with ~.
- main.c must keep calling stdio_init_all(), since that is what starts USB.

### Test USB in Ubuntu

To use the serial console, run  `minicom -D /dev/ttyACM0` or  `screen /dev/ttyACM0 115200`
