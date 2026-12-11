import sys
import subprocess

def install(package):
    subprocess.run(
        [sys.executable, "-m", "pip", "install", package],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
        check=True
    )

required_packages = {
    "cryptography": "cryptography",
    "pyusb": "usb",
    "libusb-package": "libusb_package",
    "lxml": "lxml"
}

for pip_name, import_name in required_packages.items():
    try:
        __import__(import_name)
    except ImportError:
        install(pip_name)

from pyicdscript import PyIcdScript
import argparse
import textwrap

def main():
    parser = argparse.ArgumentParser(
        formatter_class=argparse.RawDescriptionHelpFormatter,
        description=textwrap.dedent('''\
    Generation 4 and 5 ICD programmer for PIC, SAM and AVRs

    Basic actions:
        - ping: read the device ID or signature
        - read: read memories
        - write: write memories
        - erase: erase memories
        - search-tools: Show available tools
            '''),
        epilog=textwrap.dedent('''\
    Usage examples:
                               
        Ping a device on a kit (checks connectivity by reading its signature):
        - pyicdscript ping
                               
        Erase a device on a kit:
        - pyicdscript -t pk4 -d pic16f877 erase

        TODO : Reset a device on a kit (by entering and leaving programming mode):
        - pyicdscript reset
                               
        Read memories from the device
        - pyicdscript -t pk4 -d atmega4809 read

        TODO: Read the actual (sampled) VTG voltage from a kit or debugger:
        - pyicdscript getvoltage

        TODO: Set target supply voltage on a kit (voltage provided by -l literal argument):
        - pyicdscript setsupplyvoltage -l 3.3

            '''))
    
    parser.add_argument("action",
                        help="action to perform",
                        # This makes the action argument optional
                        # only if -V/--version or -R/release_info argument is given
                        nargs="?" if "-V" in sys.argv or "--version" in sys.argv \
                        else None,
                        default="ping",
                        # nargs='?', # this makes ping the default, and -h the only way to get usage()
                        choices=['ping', 'erase', 'read', 'write',
                                 'reset', 'search-tools', 'setsupplyvoltage', 'getvoltage','ptg-mode-on','ptg-mode-off','do-ptg','copy-image','tool-reset'])

    # Device to program
    parser.add_argument("-d", "--device",
                        type=str,
                        help="device to program")

    # No need to print read/copy contents
    parser.add_argument("-l", "--no-print",
                        type=str,
                        help="no print logs")

    # Pack path
    parser.add_argument("-p", "--packpath",
                        type=str,
                        help="path to pack")
    # PTG data path
    parser.add_argument("-g", "--device_ptg_path",
                        type=str,
                        help="path to ptg data ")

    # Tool to use
    parser.add_argument("-t", "--tool",
                        type=str,
                        help="tool to connect to")

    parser.add_argument("-s", "--serialnumber",
                        type=str,
                        help="USB serial number of the unit to use")
    
    parser.add_argument("-i", "--interface",
                        type=str,
                        help="Programming interface to use")

    parser.add_argument("-u", "--use_tool_pack",
                        action='store_true',
                        help="Use PTG data scripts than scripts.xml", default=argparse.SUPPRESS)
    
    # scripts path
    parser.add_argument("-c", "--scriptspath",
                        type=str,
                        help="path to ptg data ", default=argparse.SUPPRESS)

    parser.add_argument("-v", "--version",
                        action='store_true',
                        help="utility version", default=argparse.SUPPRESS)
    # Parse args
    arguments = parser.parse_args()

    pyICD = PyIcdScript(arguments)
    pyICD.args_action(arguments)

if __name__ == "__main__":
    sys.exit(main())