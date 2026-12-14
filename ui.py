import customtkinter as ctk
import subprocess
import os
import threading
import csv

# Set UI Theme Styles
ctk.set_appearance_mode("Dark")
ctk.set_default_color_theme("blue")

class SmartPCArchitectUI(ctk.CTk):
    def __init__(self):
        super().__init__()
        
        self.title("Smart PC Architect - System Configuration Engine")
        self.geometry("1000x800")
        
        # --- Dynamically Load the Database from CSVs ---
        self.cpus = self.load_csv("cpus.csv", "cpu")
        self.mobos = self.load_csv("motherboards.csv", "mobo")
        self.rams = self.load_csv("rams.csv", "ram")
        self.ssds = self.load_csv("ssds.csv", "ssd")
        self.gpus = self.load_csv("gpus.csv", "gpu")
        self.coolings = self.load_csv("coolings.csv", "cooling")
        self.cases = self.load_csv("cases.csv", "case")
        self.psus = self.load_csv("psus.csv", "psu")
        
        # --- FIXED: Restored Missing Tracking Variables ---
        self.selections = {
            "cpu": None, "mobo": None, "ram": None, "ssd": None, 
            "gpu": None, "cooling": None, "case": None, "psu": None
        }
        self.system_power = 0
        
        # --- FIXED: Tell the app to actually draw the screen ---
        self.create_widgets()

    # --- CSV Parsing Engine ---
    def load_csv(self, filename, category):
        data = []
        current_dir = os.path.dirname(os.path.abspath(__file__))
        filepath = os.path.join(current_dir, filename)
        
        try:
            with open(filepath, mode='r', encoding='utf-8') as file:
                reader = csv.DictReader(file)
                for row in reader:
                    # Convert strings into integers and floats where needed
                    row['id'] = int(row['id'])
                    row['price'] = float(row['price'])
                    if 'power' in row: row['power'] = int(row['power'])
                    if 'len' in row: row['len'] = int(row['len'])
                    if 'max_gpu' in row: row['max_gpu'] = int(row['max_gpu'])
                    if 'watt' in row: row['watt'] = int(row['watt'])
                    if 'liquid' in row: row['liquid'] = bool(int(row['liquid']))
                    if 'liquid_ok' in row: row['liquid_ok'] = bool(int(row['liquid_ok']))
                    data.append(row)
        except FileNotFoundError:
            print(f"CRITICAL ERROR: Missing {filename}! Create it to proceed.")
        return data

    def create_widgets(self):
        self.header = ctk.CTkLabel(self, text="SMART PC ARCHITECT", font=ctk.CTkFont(size=24, weight="bold"))
        self.header.pack(pady=20)

        self.main_frame = ctk.CTkFrame(self)
        self.main_frame.pack(fill="both", expand=True, padx=20, pady=10)
        
        # Left Panel is SCROLLABLE to fit all 8 menus
        self.left_panel = ctk.CTkScrollableFrame(self.main_frame, width=400)
        self.left_panel.pack(side="left", fill="both", expand=True, padx=10, pady=10)
        
        self.right_panel = ctk.CTkFrame(self.main_frame, width=450)
        self.right_panel.pack(side="right", fill="both", expand=True, padx=10, pady=10)

        # --- LEFT PANEL: 8 SELECTION MENUS ---
        self.cpu_menu = self.create_dropdown("Step 1: CPU", self.cpus, self.on_cpu_select)
        self.mobo_menu = self.create_dropdown("Step 2: Motherboard", [], self.on_mobo_select, locked=True)
        self.ram_menu = self.create_dropdown("Step 3: RAM", [], self.on_ram_select, locked=True)
        self.ssd_menu = self.create_dropdown("Step 4: SSD", [], self.on_ssd_select, locked=True)
        self.gpu_menu = self.create_dropdown("Step 5: GPU", [], self.on_gpu_select, locked=True)
        self.cool_menu = self.create_dropdown("Step 6: Cooling", [], self.on_cool_select, locked=True)
        self.case_menu = self.create_dropdown("Step 7: Case", [], self.on_case_select, locked=True)
        self.psu_menu = self.create_dropdown("Step 8: PSU", [], self.on_psu_select, locked=True)

        self.run_btn = ctk.CTkButton(self.left_panel, text="Compile & Analyze Build", command=self.run_cpp_backend, state="disabled")
        self.run_btn.pack(fill="x", padx=20, pady=30)

        # --- RIGHT PANEL: OUTPUT ---
        self.console_label = ctk.CTkLabel(self.right_panel, text="C++ System Engineering Analytics Engine", font=ctk.CTkFont(weight="bold"))
        self.console_label.pack(pady=10)
        
        self.output_box = ctk.CTkTextbox(self.right_panel, font=ctk.CTkFont(family="Courier", size=12))
        self.output_box.pack(fill="both", expand=True, padx=15, pady=15)
        self.output_box.insert("0.0", "System status: Waiting for complete hardware configuration...\n")

    def create_dropdown(self, label_text, data_list, command_func, locked=False):
        lbl = ctk.CTkLabel(self.left_panel, text=label_text, font=ctk.CTkFont(weight="bold"))
        lbl.pack(anchor="w", padx=20, pady=(10, 2))
        options = [f"{i['name']} (${i['price']})" for i in data_list] if data_list else ["Locked..."]
        menu = ctk.CTkOptionMenu(self.left_panel, values=options, command=command_func)
        menu.pack(fill="x", padx=20, pady=5)
        if locked:
            menu.configure(state="disabled")
        else:
            menu.set("Make a selection...")
        return menu

    # --- PROGRESSIVE UNLOCKING & FILTERING LOGIC ---
    def check_lock(self, choice, menu_widget, reset_text):
        if "[LOCKED" in choice:
            self.output_box.delete("0.0", "end")
            self.output_box.insert("0.0", "ERROR: Invalid physical specification. You cannot select a locked item.")
            menu_widget.set(reset_text)
            return True
        return False

    def on_cpu_select(self, choice):
        self.lock_menus_below(1) 
        self.selections["cpu"] = next(c for c in self.cpus if c["name"] in choice)
        valid = [f"{m['name']} (${m['price']})" if m["socket"] == self.selections["cpu"]["socket"] else f"X. {m['name']} [LOCKED]" for m in self.mobos]
        self.mobo_menu.configure(values=valid, state="normal")
        self.mobo_menu.set("Select Motherboard...")

    def on_mobo_select(self, choice):
        if self.check_lock(choice, self.mobo_menu, "Select Motherboard..."): return
        self.lock_menus_below(2) 
        self.selections["mobo"] = next(m for m in self.mobos if m["name"] in choice)
        valid = [f"{r['name']} (${r['price']})" if r["gen"] == self.selections["mobo"]["ram"] else f"X. {r['name']} [LOCKED]" for r in self.rams]
        self.ram_menu.configure(values=valid, state="normal")
        self.ram_menu.set("Select RAM...")

    def on_ram_select(self, choice):
        if self.check_lock(choice, self.ram_menu, "Select RAM..."): return
        self.lock_menus_below(3) 
        self.selections["ram"] = next(r for r in self.rams if r["name"] in choice)
        self.ssd_menu.configure(values=[f"{s['name']} (${s['price']})" for s in self.ssds], state="normal")
        self.ssd_menu.set("Select SSD...")

    def on_ssd_select(self, choice):
        self.lock_menus_below(4) 
        self.selections["ssd"] = next(s for s in self.ssds if s["name"] in choice)
        self.gpu_menu.configure(values=[f"{g['name']} (${g['price']})" for g in self.gpus], state="normal")
        self.gpu_menu.set("Select GPU...")

    def on_gpu_select(self, choice):
        self.lock_menus_below(5) 
        self.selections["gpu"] = next(g for g in self.gpus if g["name"] in choice)
        self.cool_menu.configure(values=[f"{c['name']} (${c['price']})" for c in self.coolings], state="normal")
        self.cool_menu.set("Select Cooling...")

    def on_cool_select(self, choice):
        self.lock_menus_below(6) 
        self.selections["cooling"] = next(c for c in self.coolings if c["name"] in choice)
        
        valid = []
        for c in self.cases:
            is_valid = True
            if self.selections["mobo"]["size"] == "ATX" and c["max_size"] == "MINI_ITX": is_valid = False
            if self.selections["mobo"]["size"] == "MICRO_ATX" and c["max_size"] == "MINI_ITX": is_valid = False
            if self.selections["gpu"]["len"] > c["max_gpu"]: is_valid = False
            if self.selections["cooling"]["liquid"] and not c["liquid_ok"]: is_valid = False
            
            if is_valid: valid.append(f"{c['name']} (${c['price']})")
            else: valid.append(f"X. {c['name']} [LOCKED]")

        self.case_menu.configure(values=valid, state="normal")
        self.case_menu.set("Select Case...")

    def on_case_select(self, choice):
        if self.check_lock(choice, self.case_menu, "Select Case..."): return
        self.lock_menus_below(7) 
        self.selections["case"] = next(c for c in self.cases if c["name"] in choice)
        
        self.system_power = sum(self.selections[k]["power"] for k in ["cpu", "mobo", "ram", "ssd", "gpu", "cooling"])
        safe_power = self.system_power * 1.25
        
        valid = [f"{p['name']} (${p['price']})" if p["watt"] >= safe_power else f"X. {p['name']} [LOCKED: Need {int(safe_power)}W]" for p in self.psus]
        self.psu_menu.configure(values=valid, state="normal")
        self.psu_menu.set("Select PSU...")

    def on_psu_select(self, choice):
        if self.check_lock(choice, self.psu_menu, "Select PSU..."): return
        self.selections["psu"] = next(p for p in self.psus if p["name"] in choice)
        self.run_btn.configure(state="normal") # Step 8 is complete, unlock compile!

    # --- MASTER RESET DOMINO EFFECT ---
    def lock_menus_below(self, step_level):
        if step_level < 2:
            self.mobo_menu.set("Waiting for CPU...")
            self.mobo_menu.configure(state="disabled")
            self.selections["mobo"] = None  
        if step_level < 3:
            self.ram_menu.set("Waiting for Motherboard...")
            self.ram_menu.configure(state="disabled")
            self.selections["ram"] = None   
        if step_level < 4:
            self.ssd_menu.set("Waiting for RAM...")
            self.ssd_menu.configure(state="disabled")
            self.selections["ssd"] = None   
        if step_level < 5:
            self.gpu_menu.set("Waiting for SSD...")
            self.gpu_menu.configure(state="disabled")
            self.selections["gpu"] = None   
        if step_level < 6:
            self.cool_menu.set("Waiting for GPU...")
            self.cool_menu.configure(state="disabled")
            self.selections["cooling"] = None 
        if step_level < 7:
            self.case_menu.set("Waiting for Cooling...")
            self.case_menu.configure(state="disabled")
            self.selections["case"] = None  
        if step_level < 8:
            self.psu_menu.set("Waiting for Case...")
            self.psu_menu.configure(state="disabled")
            self.selections["psu"] = None   
            
        self.run_btn.configure(state="disabled")

    # --- THREADED C++ COMMUNICATION PIPELINE ---
    def run_cpp_backend(self):
        # SAFETY CHECK: Ensure the user actually selected all 8 parts
        menus = [self.cpu_menu, self.mobo_menu, self.ram_menu, self.ssd_menu, 
                 self.gpu_menu, self.cool_menu, self.case_menu, self.psu_menu]
        
        for menu in menus:
            if "Select" in menu.get() or "Waiting" in menu.get() or "Locked" in menu.get():
                self.output_box.delete("0.0", "end")
                self.output_box.insert("end", "UI SAFETY LOCK ACTIVE!\n\nYou changed a core component, which reset your incompatible downstream choices.\n\nPlease go back and select your missing parts before compiling.")
                return 

        self.run_btn.configure(state="disabled") 
        self.output_box.delete("0.0", "end")
        self.output_box.insert("end", "Booting Engineering Engine...\nCrunching calculations in C++...\n\n")
        
        threading.Thread(target=self._background_subprocess, daemon=True).start()

    def _background_subprocess(self):
        try:
            # Generate the sequential string of IDs (Matches the 1-based index in C++)
            input_data = ""
            for key in ["cpu", "mobo", "ram", "ssd", "gpu", "cooling", "case", "psu"]:
                input_data += f"{self.selections[key]['id']}\n"
                
            current_folder = os.path.dirname(os.path.abspath(__file__))
            exe_path = os.path.join(current_folder, "OOPproject.exe")

            process = subprocess.Popen(
                [exe_path], 
                stdin=subprocess.PIPE, 
                stdout=subprocess.PIPE, 
                stderr=subprocess.PIPE,
                text=True
            )
            
            stdout, stderr = process.communicate(input=input_data, timeout=3)
            self.after(0, self._update_ui_text, stdout)
            
        except subprocess.TimeoutExpired:
            process.kill()
            error_msg = ("CRITICAL C++ DEADLOCK CAUGHT!\n\n"
                         "Python approved your parts, but the C++ Engine rejected them and froze.\n"
                         "To avoid this C++ physics bug, ensure you pick matching sizes.")
            self.after(0, self._update_ui_text, error_msg)
            
        except Exception as e:
            self.after(0, self._update_ui_text, f"System Linkage Error: {str(e)}")

    def _update_ui_text(self, text):
        marker = "SYSTEM CONFIGURATION SUMMARY"
        
        if marker in text:
            # Find exactly where the final summary border starts
            start_index = text.find("==================================================\n          SYSTEM CONFIGURATION SUMMARY")
            
            if start_index != -1:
                cleaned_text = text[start_index:]
            else:
                cleaned_text = text[text.find(marker)-43:] # Backtrack to catch the border
        else:
            cleaned_text = text

        self.output_box.insert("end", cleaned_text)
        self.run_btn.configure(state="normal")

if __name__ == "__main__":
    app = SmartPCArchitectUI()
    app.mainloop()