#!/usr/bin/env python3
"""
OTA Update Script for ESP8266 PMS7003 Air Quality Monitor
Usage: python3 ota_update.py [hostname] [password]
"""

import sys
import socket
import struct
import hashlib
import time
import os

def send_ota_update(hostname="pms7003-monitor.local", password="pms7003", firmware_path=".pio/build/d1_mini/firmware.bin"):
    """Send OTA update to ESP8266"""
    
    if not os.path.exists(firmware_path):
        print(f"❌ Firmware file not found: {firmware_path}")
        print("💡 Run 'python3 -m platformio run' first to build the firmware")
        return False
    
    try:
        # Resolve hostname to IP
        print(f"🔍 Resolving hostname: {hostname}")
        ip = socket.gethostbyname(hostname)
        print(f"✅ Found IP: {ip}")
        
        # Read firmware file
        with open(firmware_path, 'rb') as f:
            firmware_data = f.read()
        
        firmware_size = len(firmware_data)
        print(f"📦 Firmware size: {firmware_size} bytes")
        
        # Calculate MD5 hash
        md5_hash = hashlib.md5(firmware_data).hexdigest()
        print(f"🔐 MD5 hash: {md5_hash}")
        
        # Connect to ESP8266
        print(f"🔌 Connecting to {ip}:8266...")
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(10)
        sock.connect((ip, 8266))
        
        # Send invitation
        invitation = f"0 {firmware_size} {md5_hash} {hostname}\n"
        sock.send(invitation.encode())
        
        # Wait for response
        response = sock.recv(1024).decode().strip()
        print(f"📨 Response: {response}")
        
        if response == "OK":
            print("✅ Invitation accepted, starting upload...")
            
            # Send firmware data in chunks
            bytes_sent = 0
            chunk_size = 1024
            
            while bytes_sent < firmware_size:
                chunk = firmware_data[bytes_sent:bytes_sent + chunk_size]
                sock.send(chunk)
                bytes_sent += len(chunk)
                
                # Show progress
                progress = (bytes_sent / firmware_size) * 100
                print(f"\r📤 Upload progress: {progress:.1f}% ({bytes_sent}/{firmware_size} bytes)", end="", flush=True)
                
                time.sleep(0.01)  # Small delay to avoid overwhelming the ESP8266
            
            print("\n✅ Upload completed!")
            
            # Wait for final response
            final_response = sock.recv(1024).decode().strip()
            print(f"📨 Final response: {final_response}")
            
            if "OK" in final_response:
                print("🎉 OTA update successful! ESP8266 is rebooting...")
                return True
            else:
                print("❌ OTA update failed!")
                return False
        else:
            print(f"❌ Invitation rejected: {response}")
            return False
            
    except socket.gaierror:
        print(f"❌ Could not resolve hostname: {hostname}")
        print("💡 Make sure the ESP8266 is connected and accessible")
        return False
    except ConnectionRefusedError:
        print(f"❌ Connection refused to {ip}:8266")
        print("💡 Make sure OTA is enabled on the ESP8266")
        return False
    except Exception as e:
        print(f"❌ Error during OTA update: {e}")
        return False
    finally:
        try:
            sock.close()
        except:
            pass

def main():
    """Main function"""
    print("🚀 ESP8266 PMS7003 OTA Update Tool")
    print("=" * 40)
    
    # Parse command line arguments
    hostname = sys.argv[1] if len(sys.argv) > 1 else "pms7003-monitor.local"
    password = sys.argv[2] if len(sys.argv) > 2 else "pms7003"
    
    print(f"🎯 Target: {hostname}")
    print(f"🔑 Password: {password}")
    print()
    
    # Check if firmware exists
    firmware_path = ".pio/build/d1_mini/firmware.bin"
    if not os.path.exists(firmware_path):
        print("❌ Firmware not found! Building firmware first...")
        os.system("python3 -m platformio run")
        print()
    
    # Perform OTA update
    success = send_ota_update(hostname, password, firmware_path)
    
    if success:
        print("\n🎉 OTA Update completed successfully!")
        print("💡 The ESP8266 should now be running the new firmware")
        print(f"🌐 Access the updated interface at: http://{hostname}")
    else:
        print("\n❌ OTA Update failed!")
        print("💡 Try the following:")
        print("   1. Check if ESP8266 is connected to WiFi")
        print("   2. Verify hostname resolution")
        print("   3. Ensure OTA is enabled in current firmware")
        print("   4. Check if firewall is blocking port 8266")

if __name__ == "__main__":
    main()
