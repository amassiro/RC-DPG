#
# split a csv exported from OMS (fills table) into fills_<year>.csv:
#   fill,delivered,recorded   (stable beams, pb^-1), sorted by fill number
#
# keep only fills at the nominal beam energy of each year: 3.5 TeV (2010-11), 4 TeV (2012), 6.5 TeV (Run 2), 6.8 TeV (Run 3)
# (drops 450 GeV / 1.38 / 2.5 / 2.68 TeV pp reference fills, p-Pb fills with energy 7.0 / 7.86 TeV in OMS,
# and 2010 fills with non-nominal energy in OMS)
# drop fills with inconsistent lumi in OMS (negative, or recorded > delivered)
# NB: 2010 lumi in OMS is not reliable (e.g. fill 1258 with 55 pb-1, total 2010 ~ 2x the public value)
#
# Run:
#   python3 splitFills.py -i "data (1).csv"     # Run 3
#   python3 splitFills.py -i data_run2.csv      # Run 2
#   python3 splitFills.py -i data_run1.csv      # Run 1
#

import argparse
import csv

parser = argparse.ArgumentParser()
parser.add_argument("-i", "--input",  default="data (1).csv", help="csv exported from OMS")
parser.add_argument("-e", "--energies",  default="3500,4000,6500,6800", help="nominal beam energies [GeV]")
parser.add_argument("-t", "--tolerance", default=50, type=float, help="tolerance on beam energy [GeV]")
args = parser.parse_args()

rows = list(csv.DictReader(open(args.input)))
energies = [float(e) for e in args.energies.split(",")]

years = {}
nskip = 0
nbad = 0
for r in rows:
  energy = float(r["energy"] or 0)
  if min([abs(energy - e) for e in energies]) > args.tolerance:
    nskip += 1
    continue
  year = r["start_time"][:4]
  delivered = float(r["delivered_lumi_stablebeams"] or 0)
  recorded  = float(r["recorded_lumi_stablebeams"]  or 0)
  if delivered < 0 or recorded < 0 or recorded > 1.001 * delivered:
    print ("bad lumi, skip fill = ", r["fill_number"], " delivered = ", delivered, " recorded = ", recorded)
    nbad += 1
    continue
  years.setdefault(year, []).append((int(r["fill_number"]), delivered, recorded))

for year in sorted(years):
  fills = sorted(years[year])
  with open("fills_" + year + ".csv", "w") as out:
    out.write("fill,delivered,recorded\n")
    for fill, delivered, recorded in fills:
      out.write(str(fill) + "," + str(delivered) + "," + str(recorded) + "\n")
  print ("year = ", year, " fills = ", len(fills), " first = ", fills[0][0], " last = ", fills[-1][0], " -> fills_" + year + ".csv")

print ("total = ", len(rows), " skipped (energy) = ", nskip, " skipped (bad lumi) = ", nbad)
