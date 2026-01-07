import socket
import struct
import time
import argparse
import random
import zlib
import sys

# Configuration
DEST_IP = "127.0.0.1"
DEST_PORT = 50051

# Protocol Constants
SYNC_WORD = 0xCAFEBABE
PACKET_FMT = "<IQffBBBffb3xI"

class MilitaryVehiclePhysics:
    def __init__(self):
        self.speed = 0.0      
        self.rpm = 700.0      
        self.temp = 85.0      
        self.oil_psi = 200.0  
        self.voltage = 24.2   
        self.gear = 0         
        self.MAX_RPM = 3200
        self.IDLE_RPM = 700
        self.MASS = 12000     
        self.DRAG_COEFF = 0.05
    
    def update(self, throttle_input, dt):
        if self.speed < 1 and throttle_input > 0: self.gear = 1
        elif self.speed > 20: self.gear = 2
        elif self.speed > 50: self.gear = 3
        
        target_rpm = self.IDLE_RPM + (throttle_input * (self.MAX_RPM - self.IDLE_RPM))
        rpm_lag = 0.1 
        self.rpm += (target_rpm - self.rpm) * rpm_lag

        force = throttle_input * 8000 
        drag = self.speed * self.speed * self.DRAG_COEFF
        acceleration = (force - drag) / self.MASS
        self.speed += acceleration * dt * 3.6 
        self.speed = max(0, self.speed)

        target_oil = 200 + (self.rpm / self.MAX_RPM) * 400
        self.oil_psi += (target_oil - self.oil_psi) * 0.2
        
        heat_gen = throttle_input * 0.05
        cooling = (self.speed / 120.0) * 0.03
        self.temp += (heat_gen - cooling)
        self.temp = max(80, min(110, self.temp)) 

        target_volt = 28.4 if self.rpm > 1000 else 24.2
        self.voltage += (target_volt - self.voltage) * 0.1

        engine_load = int(throttle_input * 100)
        
        return {
            'rpm': self.rpm, 'speed': self.speed, 'throttle': int(throttle_input * 100),
            'load': engine_load, 'temp': int(self.temp), 'oil': self.oil_psi,
            'volt': self.voltage, 'gear': self.gear
        }

def send_packet(sock, mode, rate):
    physics = MilitaryVehiclePhysics()
    interval = 1.0 / rate
    tick = 0
    current_anomaly = None
    
    print(f"[*] Background Sim Started | Mode: {mode} | Rate: {rate}Hz")
    print("[*] Generating UDP traffic on port 50051...")

    try:
        while True:
            start_gen = time.time_ns()
            
            # Driver Behavior
            cycle_time = (tick % 2000) / 2000.0 
            throttle = 0.0
            if 0.1 < cycle_time < 0.4: throttle = 0.8  
            elif 0.4 <= cycle_time < 0.8: throttle = 0.4 
            
            state = physics.update(throttle, interval)

            # Chaos Injection
            if mode == 'chaos':
                if tick % 500 == 0: current_anomaly = None
                
                # 0.5% chance to start anomaly
                if current_anomaly is None and random.random() < 0.005:
                    current_anomaly = random.choice(['oil_leak', 'voltage_spike', 'sensor_drift'])
                    print(f"[!] CHAOS INJECTED: {current_anomaly.upper()}") # Log to console, no clear screen

                if current_anomaly == 'oil_leak': state['oil'] = 50.0 
                elif current_anomaly == 'voltage_spike': state['volt'] = 35.0
                elif current_anomaly == 'sensor_drift': state['rpm'] = 8000 

            # Pack Data
            current_time = time.time_ns()
            packed_data = struct.pack(PACKET_FMT, SYNC_WORD, current_time, 
                state['rpm'], state['speed'], state['throttle'], state['load'], 
                state['temp'], state['oil'], state['volt'], state['gear'], 0)
            
            crc = zlib.crc32(packed_data[:-4]) & 0xffffffff
            final_packet = struct.pack(PACKET_FMT, SYNC_WORD, current_time, 
                state['rpm'], state['speed'], state['throttle'], state['load'], 
                state['temp'], state['oil'], state['volt'], state['gear'], crc)

            sock.sendto(final_packet, (DEST_IP, DEST_PORT))
            tick += 1
            
            elapsed = (time.time_ns() - start_gen) / 1e9
            sleep_time = interval - elapsed
            if sleep_time > 0: time.sleep(sleep_time)

    except KeyboardInterrupt:
        print("\n[*] Stopping Sim.")

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument('--mode', choices=['peace', 'chaos'], default='peace')
    parser.add_argument('--rate', type=int, default=100)
    args = parser.parse_args()

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    send_packet(sock, args.mode, args.rate)