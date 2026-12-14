#!/usr/bin/env python3
"""Validate the recorded PS5 source snapshot and explicit Android adaptations."""
import hashlib,json,pathlib,subprocess
ROOT=pathlib.Path(__file__).resolve().parents[1]
def main():
 manifest=json.loads((ROOT/'shared/UPSTREAM.json').read_text());errors=[]
 for name,original in manifest['files'].items():
  path=ROOT/'shared/native-app'/name
  actual=hashlib.sha256(path.read_bytes()).hexdigest() if path.is_file() else None
  expected=manifest.get('adaptedFiles',{}).get(name,original)
  if actual!=expected:errors.append(name)
 ports=json.loads((ROOT/'shared/native-app/third_party/cloudstream-ports/PORTS.json').read_text())['ports']
 for port in ports:
  path=ROOT/'app/src/main/assets/core/cloudstream'/(port['id']+'.js')
  if not path.is_file() or hashlib.sha256(path.read_bytes()).hexdigest()!=port['sha256']:errors.append('APK provider '+port['id'])
 for asset,source in [('provider-runtime.js','third_party/provider-runtime/runtime.js'),('provider-applications.json','app/provider-applications.json'),('tracker-applications.json','app/tracker-applications.json')]:
  if (ROOT/'app/src/main/assets/core'/asset).read_bytes()!=(ROOT/'shared/native-app'/source).read_bytes():errors.append('APK asset '+asset)
 if (ROOT/'.git').exists():
  tracked=set(subprocess.check_output(['git','ls-files'],cwd=ROOT,text=True).splitlines())
  errors.extend(name+' (not tracked)' for name in manifest['files'] if 'shared/native-app/'+name not in tracked)
 if errors:raise SystemExit('Unrecorded shared-source changes: '+', '.join(errors))
 print(f"PASS upstream provenance: {manifest['release']} at {manifest['commit']}; {len(manifest['files'])} files, {len(manifest.get('adaptedFiles',{}))} Android adaptations")
if __name__=='__main__':main()
