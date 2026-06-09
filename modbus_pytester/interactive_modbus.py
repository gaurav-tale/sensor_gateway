import minimalmodbus
import serial
import sys

def get_int_input(prompt: str, min_val: int = None, max_val: int = None, default: int = None) -> int:
    """Helper to get a valid integer input from the user."""
    while True:
        try:
            raw = input(prompt).strip()
            if not raw and default is not None:
                return default
            if raw.lower() in ('q', 'exit'):
                return 0
            val = int(raw)
            if min_val is not None and val < min_val:
                print(f"Error: Value must be >= {min_val}")
                continue
            if max_val is not None and val > max_val:
                print(f"Error: Value must be <= {max_val}")
                continue
            return val
        except ValueError:
            print("Error: Invalid integer. Please try again.")

def get_list_input(prompt: str) -> list:
    """Helper to get a comma-separated list of integers from the user."""
    while True:
        try:
            raw = input(prompt).strip()
            if not raw:
                print("Error: Input cannot be empty.")
                continue
            return [int(x.strip()) for x in raw.split(",")]
        except ValueError:
            print("Error: Invalid list format. Please enter comma-separated numbers (e.g., 1, 2, 3).")

def scan_slave_ids(instrument):
    print("\nScanning Modbus Slave IDs (1 to 255)...")
    print("This will attempt to read Holding Register 1 using a short timeout (50ms).")
    
    # Save original settings
    orig_timeout = instrument.serial.timeout
    orig_debug = instrument.debug
    
    # Configure for fast scanning
    instrument.serial.timeout = 0.05  # 50ms timeout
    instrument.debug = False
    
    found_devices = []
    
    for slave_id in range(1, 256):
        sys.stdout.write(f"\rScanning Slave ID: {slave_id}/255...")
        sys.stdout.flush()
        
        instrument.address = slave_id
        try:
            # Read 1 register at address 1
            value = instrument.read_register(1, functioncode=3)
            # If successful, device responded!
            found_devices.append((slave_id, value))
            print(f"\n[+] Found Device at Slave ID: {slave_id} (Reg 1 Value: {value})")
        except Exception:
            # Ignore timeout or communication error
            pass
            
    print("\r" + " " * 40 + "\r")  # Clear scanning line
    print("=" * 45)
    print("               Scan Results                 ")
    print("=" * 45)
    if found_devices:
        print(f"Total devices found: {len(found_devices)}")
        for dev_id, val in found_devices:
            print(f" * Slave ID: {dev_id} (Reg 1: {val})")
    else:
        print("No responding Modbus devices found.")
    print("=" * 45)
    
    # Restore original settings
    instrument.serial.timeout = orig_timeout
    instrument.debug = orig_debug

def main():
    print("=" * 60)
    print("      Interactive Modbus RTU Master (minimalmodbus)      ")
    print("=" * 60)

    # 1. Get Serial Port Configuration
    port = input("Enter serial port (e.g., COM3, /dev/ttyUSB0): ").strip()
    if not port:
        print("Error: Port name cannot be empty.")
        sys.exit(1)

    # Initialize minimalmodbus Instrument with a temporary address
    try:
        instrument = minimalmodbus.Instrument(port, 1)
        instrument.serial.baudrate = 115200
        instrument.serial.bytesize = 8
        instrument.serial.parity = serial.PARITY_NONE
        instrument.serial.stopbits = 1
        instrument.serial.timeout = 1.0  # 1 second timeout
        instrument.debug = False         # Keep debug disabled during initial ID selection/scan
    except Exception as e:
        print(f"\nFailed to configure serial port: {e}")
        sys.exit(1)

    # 2. Get initial Slave ID or Scan
    print("\nIf you do not know the Slave ID, you can scan the bus.")
    while True:
        raw_id = input("Enter initial Slave ID (1-247) [1] or type 's' to scan: ").strip().lower()
        if not raw_id:
            slave_id = 1
            instrument.address = slave_id
            break
        if raw_id in ('q', 'exit'):
            instrument.serial.close()
            sys.exit(0)
        if raw_id == 's':
            scan_slave_ids(instrument)
            # Re-prompt so they can input the discovered ID
            continue
        try:
            val = int(raw_id)
            if val < 1 or val > 247:
                print("Error: Slave ID must be between 1 and 247.")
                continue
            slave_id = val
            instrument.address = slave_id
            break
        except ValueError:
            print("Error: Invalid input. Enter a number (1-247), 's' to scan, or 'q' to quit.")

    # Enable debug mode by default now that setup is complete
    instrument.debug = True
    print(f"\nSuccessfully configured Modbus Master on {port} (115200 Baud), Slave ID {instrument.address}")
    print("Raw Modbus frames (TX/RX) will be displayed below for each request.")

    # 3. Interactive Menu Loop
    while True:
        target_slave_id = get_int_input(f"\nEnter Target Slave ID (1-247, or 0/q to exit) [{instrument.address}]: ", 0, 247, default=instrument.address)
        if target_slave_id == 0:
            print("\nExiting. Goodbye!")
            instrument.serial.close()
            break
        instrument.address = target_slave_id

        print("\n" + "=" * 45)
        print("                  MENU                      ")
        print("=" * 45)
        print("1. Read Coils (FC 01)")
        print("2. Read Discrete Inputs (FC 02)")
        print("3. Read Holding Registers (FC 03)")
        print("4. Read Input Registers (FC 04)")
        print("5. Write Single Coil (FC 05)")
        print("6. Write Single Holding Register (FC 06)")
        print("7. Write Multiple Coils (FC 15)")
        print("8. Write Multiple Holding Registers (FC 16)")
        print("9. Scan Modbus IDs (1-255)")
        print("10. Toggle Debug Mode (Raw Hex Bytes)")
        print("11. Exit")
        print("-" * 45)
        
        choice = get_int_input("Select an option (1-11): ", 1, 11)
        
        if choice == 11:
            print("\nExiting. Goodbye!")
            instrument.serial.close()
            break

        try:
            if choice == 1:
                # Read Coils
                addr = get_int_input("Enter starting address (0-65535): ", 0, 65535)
                qty = get_int_input("Enter quantity of coils to read (1-2000): ", 1, 2000)
                values = instrument.read_bits(addr, qty, functioncode=1)
                print(f"\nResponse [Coils {addr} to {addr + qty - 1}]: {values}")

            elif choice == 2:
                # Read Discrete Inputs
                addr = get_int_input("Enter starting address (0-65535): ", 0, 65535)
                qty = get_int_input("Enter quantity of inputs to read (1-2000): ", 1, 2000)
                values = instrument.read_bits(addr, qty, functioncode=2)
                print(f"\nResponse [Inputs {addr} to {addr + qty - 1}]: {values}")

            elif choice == 3:
                # Read Holding Registers
                addr = get_int_input("Enter starting address (0-65535): ", 0, 65535)
                qty = get_int_input("Enter quantity of registers to read (1-125): ", 1, 125)
                values = instrument.read_registers(addr, qty, functioncode=3)
                print(f"\nResponse [Holding Regs {addr} to {addr + qty - 1}]: {values}")

            elif choice == 4:
                # Read Input Registers
                addr = get_int_input("Enter starting address (0-65535): ", 0, 65535)
                qty = get_int_input("Enter quantity of registers to read (1-125): ", 1, 125)
                values = instrument.read_registers(addr, qty, functioncode=4)
                print(f"\nResponse [Input Regs {addr} to {addr + qty - 1}]: {values}")

            elif choice == 5:
                # Write Single Coil
                addr = get_int_input("Enter coil address (0-65535): ", 0, 65535)
                val = get_int_input("Enter value to write (0 = OFF, 1 = ON): ", 0, 1)
                instrument.write_bit(addr, val, functioncode=5)
                print(f"\nSuccessfully wrote {val} to Coil {addr}")

            elif choice == 6:
                # Write Single Register
                addr = get_int_input("Enter register address (0-65535): ", 0, 65535)
                val = get_int_input("Enter value to write (0-65535): ", 0, 65535)
                instrument.write_register(addr, val, functioncode=6)
                print(f"\nSuccessfully wrote {val} to Register {addr}")

            elif choice == 7:
                # Write Multiple Coils
                addr = get_int_input("Enter starting address (0-65535): ", 0, 65535)
                raw_values = get_list_input("Enter coil values as comma-separated 0s or 1s (e.g. 1,0,1): ")
                # Convert integers to booleans
                bool_values = [bool(x) for x in raw_values]
                instrument.write_bits(addr, bool_values)
                print(f"\nSuccessfully wrote multiple values starting at Coil {addr}")

            elif choice == 8:
                # Write Multiple Registers
                addr = get_int_input("Enter starting address (0-65535): ", 0, 65535)
                values = get_list_input("Enter register values as comma-separated numbers (e.g. 100, 200, 300): ")
                instrument.write_registers(addr, values)
                print(f"\nSuccessfully wrote multiple values starting at Register {addr}")

            elif choice == 9:
                scan_slave_ids(instrument)

            elif choice == 10:
                instrument.debug = not instrument.debug
                print(f"\nDebug Mode (Raw Hex Bytes) is now {'ENABLED' if instrument.debug else 'DISABLED'}")

        except Exception as e:
            print(f"\nModbus Error: {e}")

if __name__ == "__main__":
    main()
