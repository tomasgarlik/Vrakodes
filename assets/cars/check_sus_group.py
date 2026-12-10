import re
from pathlib import Path

# Najde "group": nasledovane mezerami a celym cislem
pattern = re.compile(r'"group"\s*:\s*(-?\d+)')

total_files = 0
total_matches = 0

for path in Path('.').rglob('vehicle.json'):
    try:
        text = path.read_text(encoding='utf-8', errors='ignore')
    except OSError as e:
        print(f"Chyba při čtení {path}: {e}")
        continue

    matches = [int(val) for val in pattern.findall(text) if int(val) > 10]
    if matches:
        total_files += 1
        total_matches += len(matches)
        print(f"{path} -> {len(matches)}x (hodnoty: {matches})")

print(f"\nCelkem: {total_matches} výskytů v {total_files} souborech.")