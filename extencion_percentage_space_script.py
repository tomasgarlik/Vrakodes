import os
from collections import defaultdict

CESTA_KE_SLOZCE = "."

velikosti_podle_pripony = defaultdict(int)
celkova_velikost = 0

for koren, slozky, soubory in os.walk(CESTA_KE_SLOZCE):
    for soubor in soubory:
        cesta = os.path.join(koren, soubor)
        try:
            velikost = os.path.getsize(cesta)
            _, pripona = os.path.splitext(soubor)
            pripona = pripona.lower() if pripona else "(bez přípony)"
            
            velikosti_podle_pripony[pripona] += velikost
            celkova_velikost += velikost
        except OSError:
            pass

if celkova_velikost == 0:
    print("Složka je prázdná nebo neexistuje.")
else:
    serazeno = sorted(velikosti_podle_pripony.items(), key=lambda x: x[1], reverse=True)
    
    print(f"Analyzovaná složka: {os.path.abspath(CESTA_KE_SLOZCE)}")
    print(f"Celková velikost:   {celkova_velikost / (1024**3):.2f} GB ({celkova_velikost / (1024**2):.2f} MB)\n")
    print(f"{'Přípona':<15} | {'Velikost (MB)':>13} | {'Podíl':>7}")
    print("-" * 41)
    
    for pripona, bajty in serazeno:
        procenta = (bajty / celkova_velikost) * 100
        mb = bajty / (1024**2)
        print(f"{pripona:<15} | {mb:>13.2f} | {procenta:>6.2f} %")