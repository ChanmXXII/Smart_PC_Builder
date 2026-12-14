#!/usr/bin/env python3
"""Check data/prices.csv after you edit it, and set the "prices as of" date.

    python tools/update_prices.py              # date = today
    python tools/update_prices.py 2026-03-31   # or a date you choose

Edit data/prices.csv in Excel or Google Sheets (keep the columns), then run this.
It stops with a clear message if a part has no price, a price isn't a number,
or a name doesn't match the parts files.
"""
import csv, datetime, os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA = os.path.join(ROOT, 'data')
CATEGORIES = ['cpus', 'motherboards', 'rams', 'ssds', 'gpus', 'coolers', 'cases', 'psus']


def read(path):
    with open(path, newline='', encoding='utf-8-sig') as f:
        return list(csv.DictReader(f))


def main():
    date = sys.argv[1] if len(sys.argv) > 1 else datetime.date.today().isoformat()
    try:
        datetime.date.fromisoformat(date)
    except ValueError:
        sys.exit(f'Date must look like 2026-03-31, got "{date}"')

    parts = {(cat, r['id']): r['name'] for cat in CATEGORIES for r in read(os.path.join(DATA, 'parts', cat + '.csv'))}
    prices = read(os.path.join(DATA, 'prices.csv'))
    problems, seen = [], set()
    for line, r in enumerate(prices, 2):
        key = (r.get('category', '').strip(), r.get('id', '').strip())
        if key not in parts:
            problems.append(f'line {line}: no {key[0]} with id {key[1]} in data/parts')
            continue
        if r['name'].strip() != parts[key]:
            problems.append(f'line {line}: name "{r["name"]}" should be "{parts[key]}"')
        try:
            if float(r['price']) <= 0:
                raise ValueError
        except ValueError:
            problems.append(f'line {line}: price "{r["price"]}" is not a positive number')
        if key in seen:
            problems.append(f'line {line}: {key[0]} id {key[1]} is listed twice')
        seen.add(key)
    for key, name in parts.items():
        if key not in seen:
            problems.append(f'missing price for {key[0]} id {key[1]} ({name})')

    if problems:
        print('prices.csv has problems:')
        for p in problems:
            print('  -', p)
        sys.exit(1)

    # Rewrite cleanly (2 decimals, Unix line endings) so Excel quirks don't end up in git.
    with open(os.path.join(DATA, 'prices.csv'), 'w', newline='', encoding='utf-8') as f:
        w = csv.writer(f, lineterminator='\n')
        w.writerow(['category', 'id', 'name', 'price'])
        for r in prices:
            w.writerow([r['category'].strip(), r['id'].strip(), r['name'].strip(), f"{float(r['price']):.2f}"])
    with open(os.path.join(DATA, 'prices_date.txt'), 'w') as f:
        f.write(date + '\n')
    print(f'OK: {len(prices)} prices checked, dated {date}. Commit data/prices.csv and data/prices_date.txt.')


if __name__ == '__main__':
    main()
