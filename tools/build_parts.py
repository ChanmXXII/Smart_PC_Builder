#!/usr/bin/env python3
"""Build the app's parts data from the open PC Part Dataset.

    python tools/build_parts.py                      # downloads the dataset into .cache/
    python tools/build_parts.py --dataset path/csv   # or use a local copy of its data/csv folder

Source: https://github.com/docyx/pc-part-dataset (MIT, scraped from PCPartPicker).
The dataset has names, prices and most specs. A few things the app needs are not in it,
so they are filled in here from small tables (CPU socket and power, GPU board power,
case clearances, performance tiers). Those values are approximate.

Writes:
    data/parts/<category>.csv   specs (no prices)
    data/prices.csv             one price per part, the file you update every month or quarter
    data/prices_date.txt        when the prices are from
"""
import argparse, csv, os, sys, urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATASET_URL = 'https://raw.githubusercontent.com/docyx/pc-part-dataset/main/data/csv/{}.csv'
DATASET_DATE = '2025-07-23'   # "Last updated" in the dataset's README

# ---------------------------------------------------------------- picks + filled-in values
# CPU: dataset name -> (socket, power W, perf tier). Power = AMD PPT / Intel max turbo power.
CPUS = {
    'Intel Core i3-12100F':       ('LGA1700', 89, 30),
    'AMD Ryzen 5 5600':           ('AM4', 88, 42),
    'Intel Core i5-12400F':       ('LGA1700', 117, 45),
    'AMD Ryzen 7 5700X':          ('AM4', 88, 48),
    'Intel Core i5-14400F':       ('LGA1700', 148, 55),
    'AMD Ryzen 9 5900X':          ('AM4', 142, 58),
    'AMD Ryzen 5 7600':           ('AM5', 88, 64),
    'AMD Ryzen 5 9600X':          ('AM5', 88, 68),
    'AMD Ryzen 7 7700X':          ('AM5', 142, 70),
    'Intel Core Ultra 5 245K':    ('LGA1851', 159, 70),
    'Intel Core i5-14600K':       ('LGA1700', 181, 72),
    'Intel Core Ultra 7 265K':    ('LGA1851', 250, 80),
    'Intel Core i7-14700K':       ('LGA1700', 253, 82),
    'Intel Core i9-14900K':       ('LGA1700', 253, 88),
    'AMD Ryzen 7 7800X3D':        ('AM5', 162, 90),
    'AMD Ryzen 9 9950X':          ('AM5', 230, 92),
    'AMD Ryzen 7 9800X3D':        ('AM5', 162, 100),
}

# Motherboard: dataset name -> (chipset, board power W, tier). RAM type follows from socket/name.
BOARDS = {
    'Gigabyte B550M DS3H AC':              ('B550', 40, 50),
    'MSI MAG B550 TOMAHAWK':               ('B550', 45, 55),
    'Gigabyte B550I AORUS PRO AX':         ('B550', 30, 55),
    'ASRock B650 PG LIGHTNING':            ('B650', 45, 55),
    'ASRock B850M Pro-A WiFi':             ('B850', 40, 60),
    'Gigabyte B650I AX':                   ('B650', 30, 55),
    'Asus ROG STRIX B850-A GAMING WIFI':   ('B850', 45, 70),
    'Gigabyte X870E AORUS PRO':            ('X870E', 55, 85),
    'ASRock B760M-HDV/M.2 D4':             ('B760', 35, 40),
    'ASRock B760 Pro RS/D4':               ('B760', 45, 50),
    'MSI MAG B760M MORTAR WIFI II':        ('B760', 40, 60),
    'Gigabyte B760I AORUS PRO':            ('B760', 30, 60),
    'Gigabyte Z790 AORUS ELITE AX':        ('Z790', 55, 75),
    'Gigabyte B860M D3HP':                 ('B860', 40, 55),
    'ASRock B860I WiFi':                   ('B860', 30, 55),
    'MSI MAG Z890 TOMAHAWK WIFI':          ('Z890', 55, 80),
}

# RAM: (dataset name, speed field, modules field, CAS) picks the exact kit.
RAMS = [
    ('TEAMGROUP T-Force Vulcan Z 16 GB', '4,3200', '2,8', '16'),
    ('Patriot Viper Steel 32 GB',        '4,3600', '2,16', '18'),
    ('Corsair Vengeance LPX 32 GB',      '4,3600', '2,16', '18'),
    ('Crucial Classic 16 GB',            '5,5600', '2,8', '46'),
    ('TEAMGROUP T-Create Expert 32 GB',  '5,6000', '2,16', '38'),
    ('Patriot Viper Venom 32 GB',        '5,6000', '2,16', '36'),
    ('Crucial Pro 32 GB',                '5,6400', '2,16', '38'),
    ('TEAMGROUP T-Create Expert 32 GB',  '5,7200', '2,16', '34'),
    ('G.Skill Ripjaws S5 64 GB',         '5,6000', '2,32', '36'),
    ('Kingston FURY Renegade 96 GB',     '5,6000', '2,48', '32'),
]

# SSD: (dataset name, capacity GB) -> (power W, tier)
SSDS = {
    ('Kingston NV3', '500'):          (5, 40),
    ('Crucial P3', '1000'):           (5, 45),
    ('Kingston NV3', '1000'):         (5, 55),
    ('Crucial P3 Plus', '2000'):      (6, 60),
    ('Samsung 990 EVO', '2000'):      (6, 68),
    ('Samsung 990 Pro', '1000'):      (7, 78),
    ('SK Hynix Platinum P41', '2000'): (7, 82),
    ('Crucial T500', '2000'):         (7, 82),
    ('Samsung 990 Pro', '2000'):      (8, 85),
    ('Samsung 990 Pro', '4000'):      (9, 88),
    ('Crucial T705', '2000'):         (11, 100),
}

# GPU: chipset -> (board power W, tier). The cheapest listed card of each chipset is used.
GPUS = {
    'Radeon RX 6600':          (132, 21),
    'GeForce RTX 3060 12GB':   (170, 24),
    'Radeon RX 7600':          (165, 26),
    'Arc B580':                (190, 30),
    'GeForce RTX 5060':        (145, 33),
    'GeForce RTX 4060 Ti':     (160, 36),
    'Radeon RX 9060 XT':       (160, 38),
    'GeForce RTX 5060 Ti':     (180, 40),
    'Radeon RX 7700 XT':       (245, 44),
    'GeForce RTX 5070':        (250, 55),
    'GeForce RTX 4070 SUPER':  (220, 56),
    'Radeon RX 9070':          (220, 60),
    'Radeon RX 9070 XT':       (304, 67),
    'GeForce RTX 5070 Ti':     (300, 68),
    'Radeon RX 7900 XTX':      (355, 74),
    'GeForce RTX 5080':        (360, 76),
    'GeForce RTX 5090':        (575, 100),
}

# Cooler: dataset name -> (cooling capacity W, power W). Radiator size comes from the dataset.
COOLERS = {
    'Thermalright Assassin X 120 Refined SE': (150, 3),
    'Cooler Master Hyper 212 Black Edition':  (150, 3),
    'Thermalright Peerless Assassin 120 SE':  (220, 5),
    'Thermalright Phantom Spirit 120 SE':     (220, 5),
    'ARCTIC Freezer 36':                      (200, 4),
    'Noctua NH-U12S':                         (180, 3),
    'be quiet! Dark Rock Pro 5':              (250, 5),
    'Noctua NH-D15 G2':                       (260, 5),
    'NZXT Kraken 240':                        (250, 10),
    'Corsair iCUE H100i ELITE CAPELLIX XT':   (250, 12),
    'ARCTIC Liquid Freezer III Pro 360':      (300, 15),
    'Corsair NAUTILUS 360 RS':                (300, 15),
    'NZXT Kraken 360':                        (300, 15),
}

# Case: dataset name -> (max GPU length mm, max radiator mm (0 = none), PSU size).
# From the makers' spec pages; check before buying.
CASES = {
    'Cooler Master MasterBox Q300L': (360, 240, 'ATX'),
    'Thermaltake Versa H18':         (350, 240, 'ATX'),
    'Lian Li A3-mATX':               (415, 360, 'ATX'),
    'Jonsbo D31 MESH':               (400, 240, 'ATX'),
    'NZXT H5 Flow (2024)':           (365, 360, 'ATX'),
    'Fractal Design Pop Air':        (405, 280, 'ATX'),
    'Montech AIR 903 MAX':           (400, 360, 'ATX'),
    'Corsair 3500X':                 (400, 360, 'ATX'),
    'Corsair 4000D Airflow':         (360, 360, 'ATX'),
    'Lian Li LANCOOL 216':           (392, 360, 'ATX'),
    'Fractal Design North':          (355, 360, 'ATX'),
    'Fractal Design Ridge PCIe 4.0': (335, 0, 'SFX'),
    'Lian Li A4-H20 A4':             (322, 240, 'SFX'),
}

# PSU: (dataset name, wattage, type) picks the exact unit.
PSUS = [
    ('MSI MAG A550BN', '550', 'ATX'),
    ('MSI MAG A650BN', '650', 'ATX'),
    ('MSI MAG A750GL PCIE5', '750', 'ATX'),
    ('MSI MAG A850GL PCIE5', '850', 'ATX'),
    ('Corsair RM850x (2024)', '850', 'ATX'),
    ('Corsair RM1000e (2023)', '1000', 'ATX'),
    ('Montech CENTURY II', '1200', 'ATX'),
    ('Corsair HX1500i (2023)', '1500', 'ATX'),
    ('Corsair SF750 (2024)', '750', 'SFX'),
    ('Lian Li SP850', '850', 'SFX'),
    ('Corsair SF1000 (2024)', '1000', 'SFX'),
]


# ---------------------------------------------------------------- helpers
def load(dataset_dir, cat):
    path = os.path.join(dataset_dir, cat + '.csv')
    if not os.path.exists(path):
        os.makedirs(dataset_dir, exist_ok=True)
        print(f'downloading {cat}.csv ...')
        urllib.request.urlretrieve(DATASET_URL.format(cat), path)
    with open(path, newline='', encoding='utf-8') as f:
        return [r for r in csv.DictReader(f) if r['price']]


def cheapest(rows, what):
    if not rows:
        sys.exit(f'Not found in the dataset: {what}. It may have been renamed or delisted; update the pick list.')
    return min(rows, key=lambda r: float(r['price']))


def form_factor(text):
    t = text.lower()
    if 'itx' in t: return 'MINI_ITX'
    if 'micro' in t: return 'MICRO_ATX'
    return 'ATX'


def ram_gen_for_board(socket, name):
    if socket == 'AM4': return 'DDR4'
    if socket == 'LGA1700' and ('D4' in name or 'DDR4' in name): return 'DDR4'
    return 'DDR5'


def write(path, header, rows):
    with open(path, 'w', newline='', encoding='utf-8') as f:
        w = csv.writer(f, lineterminator='\n')
        w.writerow(header); w.writerows(rows)


# ---------------------------------------------------------------- build
def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--dataset', default=os.path.join(ROOT, '.cache', 'pc-part-dataset'))
    args = ap.parse_args()
    D = lambda cat: load(args.dataset, cat)
    parts, prices = {}, []

    def add(cat, header, row, price):
        parts.setdefault(cat, (header, []))[1].append(row)
        prices.append((cat, row[0], row[1], f'{float(price):.2f}'))

    data = D('cpu')
    for i, (name, (sock, pw, tier)) in enumerate(sorted(CPUS.items(), key=lambda kv: kv[1][2]), 1):
        r = cheapest([r for r in data if r['name'] == name], name)
        add('cpus', ['id', 'name', 'socket', 'cores', 'arch', 'power', 'tier'],
            [i, name, sock, r['core_count'], r['microarchitecture'], pw, tier], r['price'])

    data = D('motherboard')
    for i, (name, (chipset, pw, tier)) in enumerate(BOARDS.items(), 1):
        r = cheapest([r for r in data if r['name'] == name], name)
        add('motherboards', ['id', 'name', 'socket', 'chipset', 'ram', 'size', 'power', 'tier'],
            [i, name, r['socket'], chipset, ram_gen_for_board(r['socket'], name), form_factor(r['form_factor']), pw, tier],
            r['price'])

    data = D('memory')
    for i, (name, speed, modules, cas) in enumerate(RAMS, 1):
        r = cheapest([r for r in data if r['name'] == name and r['speed'] == speed and r['modules'] == modules
                      and r['cas_latency'] == cas], name)
        gen, mhz = speed.split(','); n, gb = modules.split(',')
        cap = int(n) * int(gb)
        tier = min(100, round(int(mhz) / 7200 * 70 + {16: 0, 32: 12, 64: 20, 96: 24}.get(cap, 0)))
        label = f'{name} DDR{gen}-{mhz} CL{cas}'
        add('rams', ['id', 'name', 'gen', 'speed', 'capacity', 'cas', 'power', 'tier'],
            [i, label, 'DDR' + gen, mhz, cap, cas, {16: 5, 32: 8, 64: 12, 96: 15}[cap], tier], r['price'])

    data = D('internal-hard-drive')
    for i, ((name, cap), (pw, tier)) in enumerate(SSDS.items(), 1):
        r = cheapest([r for r in data if r['name'] == name and r['capacity'] == cap and r['type'] == 'SSD'], name)
        label = f'{name} {int(cap) // 1000}TB' if int(cap) >= 1000 else f'{name} {cap}GB'
        add('ssds', ['id', 'name', 'capacity', 'interface', 'power', 'tier'],
            [i, label, cap, r['interface'].replace('M.2 ', ''), pw, tier], r['price'])

    data = D('video-card')
    for i, (chip, (pw, tier)) in enumerate(GPUS.items(), 1):
        r = cheapest([r for r in data if r['chipset'] == chip and r['length']], chip)
        model = r['name'] if chip.split()[-1] in r['name'] else f"{r['name']}"
        label = f'{chip} ({model})'
        add('gpus', ['id', 'name', 'chipset', 'vram', 'length', 'power', 'tier'],
            [i, label, chip, r['memory'], r['length'], pw, tier], r['price'])

    data = D('cpu-cooler')
    for i, (name, (cap, pw)) in enumerate(COOLERS.items(), 1):
        r = cheapest([r for r in data if r['name'] == name], name)
        add('coolers', ['id', 'name', 'radiator', 'capacity', 'power'],
            [i, name, r['size'] or 0, cap, pw], r['price'])

    data = D('case')
    for i, (name, (gpu, rad, psu)) in enumerate(CASES.items(), 1):
        r = cheapest([r for r in data if r['name'] == name], name)
        add('cases', ['id', 'name', 'max_board', 'max_gpu', 'max_radiator', 'psu_size'],
            [i, name, form_factor(r['type']), gpu, rad, psu], r['price'])

    data = D('power-supply')
    for i, (name, watt, kind) in enumerate(PSUS, 1):
        r = cheapest([r for r in data if r['name'] == name and r['wattage'] == watt and r['type'] == kind], name)
        label = f"{name} {watt}W {r['efficiency'].title()}".replace(' Gold', ' 80+ Gold').replace(' Platinum', ' 80+ Platinum').replace(' Bronze', ' 80+ Bronze').strip()
        add('psus', ['id', 'name', 'wattage', 'size', 'efficiency'], [i, label, watt, kind, r['efficiency']], r['price'])

    os.makedirs(os.path.join(ROOT, 'data', 'parts'), exist_ok=True)
    for cat, (header, rows) in parts.items():
        write(os.path.join(ROOT, 'data', 'parts', cat + '.csv'), header, rows)
        print(f'{cat:13} {len(rows):3} parts')
    write(os.path.join(ROOT, 'data', 'prices.csv'), ['category', 'id', 'name', 'price'], prices)
    with open(os.path.join(ROOT, 'data', 'prices_date.txt'), 'w') as f:
        f.write(DATASET_DATE + '\n')
    print(f'prices.csv    {len(prices):3} prices (as of {DATASET_DATE})')


if __name__ == '__main__':
    main()
