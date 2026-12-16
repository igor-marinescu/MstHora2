# MstHora2

MstHora2 - the second improved version of the MstHora project (digital watch based on Raspberry Pi Pico).

## r_pico_lib

`r_pico_lib` is used as library and added as submodule.

### Adding r_pico_lib

```bash
git submodule add "git@github.com:igor-marinescu/r_pico_lib.git" lib/r_pico_lib
git commit -m "Adding r_pico_lib as submodule"
git push
```

### Updating r_pico_lib

When `r_pico_lib` has been changed (new changes commited and pushed to the `r_pico_lib` repository), we need to update the main project to point to the new commits in `r_pico_lib`.

Pull the latest commit from the `r_pico_lib` remote:

```bash
git submodule update --remote --recursive
```

The main project now shows the submodule as changed (`git status` shows `modified: lib/r_pico_lib (new commits)`). 
Record the new commit and push it:

```bash
git add lib/r_pico_lib
git commit -m "Update lib/r_pico_lib submodule to latest"
git push
```

If you skip this, other clones (and your own fresh checkouts) will keep getting the old submodule commit.

For other machines or clones: once that commit is pushed, another clone gets the new files with: 

```bash
git pull
git submodule update --init --recursive
```

At that point the plain `update` is enough, because the main project now points to the new commit.

## Cloning MstHora2

```bash
git clone "git@github.com:igor-marinescu/MstHora2.git"
cd MstHora2
git submodule update --init --recursive
```

## Building MstHora2

```bash
mkdir build
cd build
cmake -DIO_INTERFACE=USB ../src
make
make flash
```

## CLI/Logging (USB/UART)

There are two CLI/Logging options UART or USB (pico_stdio_usb).

How to select USB (from `build` directory):

```
cmake -DIO_INTERFACE=USB ../src
```

How to select UART (from `build` directory):

```
cmake -DIO_INTERFACE=UART ../src
```

CMake remembers the value in its cache, so it stays set until you pass the other one. You can also change the default in CMakeLists.txt, but that only takes effect on a fresh build directory.

Differences in USB mode

- Startup messages are lost if no terminal has the COM port open yet, such as the "Hello world" line. If you want the board to wait for the PC at startup, CMakeLists.txt has a commented-out line for PICO_STDIO_USB_CONNECT_WAIT_TIMEOUT_MS; uncomment it to wait up to that many milliseconds.
- Output can briefly block. uart_drv puts output into a 64 KB buffer and never waits. USB stdio can wait a short time when its buffer is full, but only while the PC is connected. Very large bursts, like a long memdump, are therefore paced by the PC instead of being dropped with ~.
- main.c must keep calling stdio_init_all(), since that is what starts USB.

### Test USB in Ubuntu

To use the serial console, run  `minicom -D /dev/ttyACM0` or  `screen /dev/ttyACM0 115200`
