"""Smart PC Architect: desktop window.

    pip install customtkinter
    python app/ui.py

The window never decides what fits: every list and every check comes from the
C++ engine (build/pc_architect), so the app and the engine can't disagree.
"""
import json
import os
import subprocess
import sys

import customtkinter as ctk

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA_DIR = os.path.join(ROOT, 'data')
EXE = '.exe' if os.name == 'nt' else ''
ENGINE_CANDIDATES = [
    os.path.join(ROOT, 'build', 'pc_architect' + EXE),
    os.path.join(ROOT, 'build', 'Release', 'pc_architect' + EXE),   # Visual Studio
    os.path.join(ROOT, 'build', 'Debug', 'pc_architect' + EXE),
]

STEPS = ['CPU', 'Motherboard', 'RAM', 'SSD', 'GPU', 'Cooler', 'Case', 'PSU']
HINTS = {
    'CPU': 'The processor decides which motherboards fit (socket).',
    'Motherboard': 'Must match your CPU socket. It decides the RAM type and the case size.',
    'RAM': 'Must match the board: DDR4 or DDR5.',
    'SSD': 'All of these fit any board here.',
    'GPU': 'Watch the length: the case has to fit it.',
    'Cooler': 'Should handle your CPU\'s power. Liquid coolers need room in the case.',
    'Case': 'Must fit your board size, GPU length and radiator.',
    'PSU': 'Needs your full load plus 25% headroom.',
}
SORTS = ['Price: low to high', 'Price: high to low', 'Performance', 'Name']

GREEN, RED, AMBER, BLUE = '#2fa36b', '#d9534f', '#e0a526', '#3b8ed0'
CARD, CARD_HOVER, MUTED = ('gray86', 'gray20'), ('gray80', 'gray26'), ('gray45', 'gray60')


class Engine:
    """Runs the C++ engine and returns its JSON."""

    def __init__(self):
        self.path = next((p for p in ENGINE_CANDIDATES if os.path.exists(p)), None)
        self.cache = {}

    def call(self, *args):
        key = tuple(str(a) for a in args)
        if key in self.cache:
            return self.cache[key]
        if not self.path:
            raise RuntimeError('The C++ engine is not built yet.\n\nRun this in the project folder:\n'
                               'cmake -B build && cmake --build build')
        result = subprocess.run([self.path, '--data', DATA_DIR, *key], capture_output=True, text=True, timeout=10)
        try:
            data = json.loads(result.stdout)
        except json.JSONDecodeError:
            raise RuntimeError(f'The engine gave no answer.\n{result.stderr.strip()}')
        if 'error' in data:
            raise RuntimeError(data['error'])
        self.cache[key] = data
        return data

    def options(self, step, earlier_ids):
        return self.call('options', step + 1, *earlier_ids)['parts']

    def evaluate(self, ids):
        return self.call('evaluate', *ids)


class App(ctk.CTk):
    def __init__(self):
        super().__init__()
        ctk.set_appearance_mode('dark')
        ctk.set_default_color_theme('blue')
        self.title('Smart PC Architect')
        self.geometry('1280x780')
        self.minsize(1100, 680)

        self.engine = Engine()
        self.picks = [None] * len(STEPS)      # chosen part (dict) per step
        self.active = 0
        try:
            self.prices_date = self.engine.call('info')['pricesDate']
        except RuntimeError as e:
            self.prices_date = '?'
            self.after(100, lambda: self.fatal(str(e)))

        self.grid_columnconfigure(0, minsize=260)
        self.grid_columnconfigure(1, weight=1)
        self.grid_columnconfigure(2, minsize=340)
        self.grid_rowconfigure(1, weight=1)
        self.build_header()
        self.build_steps()
        self.build_parts_panel()
        self.build_summary()
        self.refresh()

    # ------------------------------------------------------------------ layout
    def build_header(self):
        bar = ctk.CTkFrame(self, corner_radius=0, height=64)
        bar.grid(row=0, column=0, columnspan=3, sticky='ew')
        bar.grid_columnconfigure(1, weight=1)
        ctk.CTkLabel(bar, text='Smart PC Architect', font=ctk.CTkFont(size=22, weight='bold')).grid(
            row=0, column=0, padx=20, pady=(12, 0), sticky='w')
        ctk.CTkLabel(bar, text=f'Pick 8 parts. Everything is checked as you go.  ·  Prices as of {self.prices_date}',
                     text_color=MUTED).grid(row=1, column=0, padx=20, pady=(0, 10), sticky='w')
        ctk.CTkButton(bar, text='Start over', width=110, fg_color='transparent', border_width=1,
                      command=self.reset).grid(row=0, column=2, rowspan=2, padx=20)

    def build_steps(self):
        side = ctk.CTkFrame(self, width=260, corner_radius=0)
        side.grid(row=1, column=0, sticky='nsew')
        ctk.CTkLabel(side, text='YOUR STEPS', text_color=MUTED, font=ctk.CTkFont(size=12, weight='bold')).pack(
            anchor='w', padx=18, pady=(16, 6))
        self.step_rows = []
        for i, name in enumerate(STEPS):
            row = ctk.CTkFrame(side, height=54, corner_radius=8)
            row.pack(fill='x', padx=12, pady=3)
            row.pack_propagate(False)
            num = ctk.CTkLabel(row, width=26, font=ctk.CTkFont(size=14, weight='bold'))
            num.place(x=10, rely=0.5, anchor='w')
            title = ctk.CTkLabel(row, text=name, anchor='w', font=ctk.CTkFont(size=13, weight='bold'))
            title.place(x=44, y=7)
            sub = ctk.CTkLabel(row, anchor='w', font=ctk.CTkFont(size=12))
            sub.place(x=44, y=27)
            for w in (row, num, title, sub):
                w.bind('<Button-1>', lambda e, i=i: self.go_to(i))
            self.step_rows.append((row, num, title, sub))

    def build_parts_panel(self):
        mid = ctk.CTkFrame(self, fg_color='transparent')
        mid.grid(row=1, column=1, sticky='nsew', padx=16, pady=12)
        mid.grid_columnconfigure(0, weight=1)
        mid.grid_rowconfigure(3, weight=1)

        self.step_title = ctk.CTkLabel(mid, font=ctk.CTkFont(size=20, weight='bold'))
        self.step_title.grid(row=0, column=0, sticky='w')
        self.step_hint = ctk.CTkLabel(mid, text_color=MUTED, anchor='w', justify='left')
        self.step_hint.grid(row=1, column=0, sticky='w', pady=(0, 8))
        self.notice_text = ''

        tools = ctk.CTkFrame(mid, fg_color='transparent')
        tools.grid(row=2, column=0, sticky='ew', pady=(0, 8))
        tools.grid_columnconfigure(0, weight=1)
        self.search = ctk.CTkEntry(tools, placeholder_text='Search parts...')
        self.search.grid(row=0, column=0, sticky='ew')
        self.search.bind('<KeyRelease>', lambda e: self.show_parts())
        self.sort = ctk.CTkOptionMenu(tools, values=SORTS, width=170, command=lambda _: self.show_parts())
        self.sort.grid(row=0, column=1, padx=8)
        self.show_locked = ctk.CTkCheckBox(tools, text='Show locked', command=self.show_parts)
        self.show_locked.select()
        self.show_locked.grid(row=0, column=2)

        self.list = ctk.CTkScrollableFrame(mid, fg_color='transparent')
        self.list.grid(row=3, column=0, sticky='nsew')
        self.list.grid_columnconfigure(0, weight=1)

    def build_summary(self):
        right = ctk.CTkFrame(self, width=340, corner_radius=0)
        right.grid(row=1, column=2, sticky='nsew')
        right.grid_propagate(False)
        right.grid_columnconfigure(0, weight=1)
        right.grid_rowconfigure(6, weight=1)

        ctk.CTkLabel(right, text='YOUR BUILD', text_color=MUTED, font=ctk.CTkFont(size=12, weight='bold')).grid(
            row=0, column=0, sticky='w', padx=18, pady=(16, 0))
        self.total = ctk.CTkLabel(right, text='$0.00', font=ctk.CTkFont(size=32, weight='bold'))
        self.total.grid(row=1, column=0, sticky='w', padx=18)
        self.count = ctk.CTkLabel(right, text_color=MUTED)
        self.count.grid(row=2, column=0, sticky='w', padx=18)

        self.power_label = ctk.CTkLabel(right, anchor='w', justify='left', wraplength=300)
        self.power_label.grid(row=3, column=0, sticky='ew', padx=18, pady=(14, 2))
        self.power_bar = ctk.CTkProgressBar(right, height=12)
        self.power_bar.grid(row=4, column=0, sticky='ew', padx=18)
        self.score = ctk.CTkLabel(right, anchor='w', justify='left', wraplength=300)
        self.score.grid(row=5, column=0, sticky='ew', padx=18, pady=(12, 6))

        self.report = ctk.CTkScrollableFrame(right, fg_color='transparent', label_text='Check & suggestions',
                                             label_font=ctk.CTkFont(size=13, weight='bold'))
        self.report.grid(row=6, column=0, sticky='nsew', padx=8, pady=(6, 12))
        self.report.grid_columnconfigure(0, weight=1)

    # ------------------------------------------------------------------ state
    def ids(self, upto=None):
        """Ids of the picks in step order, stopping at the first empty step."""
        out = []
        for p in (self.picks if upto is None else self.picks[:upto]):
            if p is None:
                break
            out.append(p['id'])
        return out

    def first_empty(self):
        return next((i for i, p in enumerate(self.picks) if p is None), len(STEPS))

    def go_to(self, step):
        if step <= self.first_empty() and step < len(STEPS):
            self.active = step
            self.clear_search()
            self.refresh()

    def choose(self, part):
        self.picks[self.active] = part
        self.recheck_later(self.active)
        self.active = min(self.first_empty(), len(STEPS) - 1)
        self.clear_search()
        self.refresh()

    def clear_search(self):
        if self.search.get():
            self.search.delete(0, 'end')
            self.focus_set()   # so the placeholder text comes back

    def recheck_later(self, changed):
        """After changing a step, drop later picks that no longer fit.
        Picks after an empty step are kept and checked once that step is filled."""
        for s in range(changed + 1, len(STEPS)):
            if self.picks[s] is None or any(p is None for p in self.picks[:s]):
                continue
            current = {p['id']: p for p in self.engine.options(s, self.ids(s))}
            still = current.get(self.picks[s]['id'])
            if still and not still['locked']:
                self.picks[s] = still
            else:
                reason = still['reason'] if still else 'no longer available'
                self.notice_text += f"Removed {self.picks[s]['name']} ({reason}).\n"
                self.picks[s] = None

    def apply(self, suggestion):
        step, part_id = suggestion['step'], suggestion['partId']
        part = next(p for p in self.engine.options(step, self.ids(step)) if p['id'] == part_id)
        self.active = step
        self.choose(part)
        self.active = step
        self.refresh()

    def reset(self):
        self.picks = [None] * len(STEPS)
        self.active = 0
        self.refresh()

    # ------------------------------------------------------------------ drawing
    def refresh(self):
        try:
            self.draw_steps()
            self.show_parts()
            self.draw_summary()
        except RuntimeError as e:
            self.fatal(str(e))

    def draw_steps(self):
        reachable = self.first_empty()
        for i, (row, num, title, sub) in enumerate(self.step_rows):
            pick = self.picks[i]
            text = pick['name'] if pick else ('Pick now' if i == self.active else 'Not picked')
            if len(text) > 28:
                text = text[:27] + '…'
            active, open_ = i == self.active, i <= reachable
            row.configure(fg_color=BLUE if active else ('gray78', 'gray22'))
            color = ('gray10', 'gray95') if open_ or pick else MUTED
            waiting = pick and i > reachable        # kept, checked again once the gap is filled
            num.configure(text='…' if waiting else ('✓' if pick else str(i + 1)),
                          text_color=('white' if active else (AMBER if waiting else GREEN if pick else color)))
            title.configure(text_color='white' if active else color)
            sub.configure(text=text, text_color='white' if active else (('gray20', 'gray75') if pick else MUTED))
            for w in (row, num, title, sub):
                w.configure(cursor='hand2' if open_ else 'arrow')

    def show_parts(self):
        step = self.active
        name = STEPS[step]
        self.step_title.configure(text=f'Step {step + 1} of 8  ·  {name}')
        hint = HINTS[name]
        if self.notice_text:
            hint = self.notice_text.strip() + '\n' + hint
            self.notice_text = ''
        self.step_hint.configure(text=hint, text_color=AMBER if hint != HINTS[name] else MUTED)

        parts = self.engine.options(step, self.ids(step))
        query = self.search.get().strip().lower()
        if query:
            parts = [p for p in parts if query in p['name'].lower() or query in p['details'].lower()]
        if not self.show_locked.get():
            parts = [p for p in parts if not p['locked']]
        order = self.sort.get()
        key = {'Price: low to high': lambda p: p['price'], 'Price: high to low': lambda p: -p['price'],
               'Performance': lambda p: -p['tier'], 'Name': lambda p: p['name']}[order]
        parts.sort(key=lambda p: (p['locked'], key(p)))

        for w in self.list.winfo_children():
            w.destroy()
        if not parts:
            ctk.CTkLabel(self.list, text='No parts match your search.', text_color=MUTED).grid(row=0, column=0, pady=30)
        for row, part in enumerate(parts):
            self.part_card(row, part)
        self.list._parent_canvas.yview_moveto(0)

    def part_card(self, row, part):
        chosen = self.picks[self.active] and self.picks[self.active]['id'] == part['id']
        card = ctk.CTkFrame(self.list, fg_color=CARD, corner_radius=10,
                            border_width=2 if chosen else 0, border_color=BLUE)
        card.grid(row=row, column=0, sticky='ew', pady=4, padx=(0, 6))
        card.grid_columnconfigure(0, weight=1)
        locked = part['locked']
        name_color = MUTED if locked else ('gray10', 'gray95')

        title = ctk.CTkLabel(card, text=part['name'], anchor='w', text_color=name_color,
                             font=ctk.CTkFont(size=14, weight='bold'))
        title.grid(row=0, column=0, sticky='w', padx=14, pady=(10, 0))
        info = ctk.CTkLabel(card, text=part['details'], anchor='w', text_color=MUTED)
        info.grid(row=1, column=0, sticky='w', padx=14, pady=(0, 10 if not locked else 0))
        price = ctk.CTkLabel(card, text=f"${part['price']:,.2f}", text_color=name_color,
                             font=ctk.CTkFont(size=15, weight='bold'))
        price.grid(row=0, column=1, padx=14, pady=(10, 0), sticky='e')
        if part['tier']:
            ctk.CTkLabel(card, text=f"Tier {part['tier']}", text_color=MUTED).grid(row=1, column=1, padx=14, sticky='e')
        if locked:
            ctk.CTkLabel(card, text=f"Locked: {part['reason']}", anchor='w', text_color=RED).grid(
                row=2, column=0, columnspan=2, sticky='w', padx=14, pady=(0, 10))
            return

        widgets = [card, title, info, price]
        for w in widgets:
            w.bind('<Button-1>', lambda e, p=part: self.choose(p))
            w.bind('<Enter>', lambda e: card.configure(fg_color=CARD_HOVER))
            w.bind('<Leave>', lambda e: card.configure(fg_color=CARD))
            w.configure(cursor='hand2')

    def draw_summary(self):
        ids = self.ids()
        n = len(ids)
        result = self.engine.evaluate(ids) if n else None
        self.total.configure(text=f"${result['totalPrice']:,.2f}" if result else '$0.00')
        waiting = sum(1 for p in self.picks if p) - n
        self.count.configure(text=f'{n} of 8 parts picked' + (f'  ·  {waiting} waiting to be re-checked' if waiting else ''))

        load = result['load'] if result else 0
        need = result['recommendedPsu'] if result else 0
        psu = result['psu'] if result else 0
        if psu:
            self.power_label.configure(text=f'Power: {load} W of {psu} W PSU  (recommended {need} W)')
            self.power_bar.set(min(load / psu, 1))
            self.power_bar.configure(progress_color=GREEN if psu >= need else RED)
        else:
            self.power_label.configure(text=f'Power at full load: {load} W' + (f'  (needs a {need} W PSU)' if load else ''))
            self.power_bar.set(min(load / 1000, 1))
            self.power_bar.configure(progress_color=AMBER)
        score = result['score'] if result else 0
        self.score.configure(text=f'Performance score: {score}/100' if score else
                             'Performance score: pick CPU, RAM, SSD and GPU first')

        for w in self.report.winfo_children():
            w.destroy()
        if not result or not result['complete']:
            ctk.CTkLabel(self.report, text='Finish all 8 steps to see the final check\nand suggestions.',
                         text_color=MUTED, justify='left').grid(row=0, column=0, sticky='w', padx=8, pady=8)
            return
        row = 0
        for problem in result['problems']:
            self.note(row, 'Problem', problem, RED); row += 1
        if result['ok']:
            self.note(row, 'All parts fit', f"Ready to buy for ${result['totalPrice']:,.2f}.", GREEN); row += 1
        for s in result['suggestions']:
            color = {'warning': AMBER, 'save': GREEN, 'upgrade': BLUE}[s['kind']]
            self.note(row, s['title'], s['detail'], color, s if s['step'] >= 0 else None); row += 1
        if result['ok'] and not result['suggestions']:
            self.note(row, 'Nothing to change', 'This build is well balanced for the price.', GREEN)

    def note(self, row, title, text, color, suggestion=None):
        box = ctk.CTkFrame(self.report, fg_color=CARD, corner_radius=8, border_width=1, border_color=color)
        box.grid(row=row, column=0, sticky='ew', pady=4, padx=4)
        box.grid_columnconfigure(0, weight=1)
        ctk.CTkLabel(box, text=title, text_color=color, anchor='w', justify='left', wraplength=270,
                     font=ctk.CTkFont(size=13, weight='bold')).grid(row=0, column=0, sticky='w', padx=10, pady=(8, 0))
        ctk.CTkLabel(box, text=text, anchor='w', justify='left', wraplength=270).grid(
            row=1, column=0, sticky='w', padx=10, pady=(0, 8))
        if suggestion:
            ctk.CTkButton(box, text='Apply', width=70, height=26, fg_color=color,
                          command=lambda: self.apply(suggestion)).grid(row=2, column=0, sticky='e', padx=10, pady=(0, 8))

    def fatal(self, message):
        for w in self.list.winfo_children():
            w.destroy()
        ctk.CTkLabel(self.list, text=message, text_color=RED, justify='left').grid(row=0, column=0, pady=40)


if __name__ == '__main__':
    App().mainloop()
