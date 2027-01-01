"""Run offline regression suites without installing anything or starting Blender."""
import argparse,shutil,subprocess,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--3d-only',dest='planner_only',action='store_true',help='Run 3D planner/CLI tests only')
    args=p.parse_args()
    suites=[(ROOT,[sys.executable,'-m','unittest','discover','-s','tests','-v'])]
    if not args.planner_only:
        if not shutil.which('node'):p.exit(1,'Node is required for the full check; use --3d-only to skip 2D tests.\n')
        base=ROOT/'modules'/'2d'
        suites.extend([(base,[sys.executable,'-m','unittest','discover','-s','tests','-v']),(base,['node','--test','integrations/charai/test.cjs'])])
    for cwd,cmd in suites:
        print(f'Checking {cwd.name}: {" ".join(cmd[1:])}',flush=True)
        subprocess.run(cmd,cwd=cwd,check=True)
    print('All requested regression suites passed.')
if __name__=='__main__':main()
