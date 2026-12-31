#!/usr/bin/env python3
"""Read-only release checks for build 148. Supply repository at b76af168,
Live artifact directory, offline evidence, native-components, window 34."""
import hashlib,sys,struct,json,mmap,re
from pathlib import Path
src,live,ev,native,window=map(Path,sys.argv[1:])
sys.path.insert(0,str(src/'experiments/run002/boot'))
from anyboot_hpkg import BFS,Package
def require(value,label):
 if not value: raise ValueError(label)
def digest(data): return hashlib.sha256(data).hexdigest()
def manifest(data,read):
 names=set()
 for row in data.decode().splitlines():
  sha,name=row.split(None,1)
  require(not Path(name).is_absolute() and '..' not in Path(name).parts and name not in names,name)
  require(digest(read(name))==sha,'checksum '+name)
  names.add(name)
 require(names,"empty manifest")
 return len(names)
def fatboot(raw):
 start,size=[struct.unpack_from('<II',raw,k+8) for k in range(446,510,16) if raw[k+4]==0xef][0]
 data=raw[start*512:(start+size)*512]
 b,s,r,n,entries,total,_,sectors=struct.unpack_from('<HBHBHHBH',data,11)
 require(b==512 and n==2 and size==total and data[54:59]==b'FAT12','ESP FAT12')
 fat=data[r*b:(r+sectors)*b]
 require(fat==data[(r+sectors)*b:(r+2*sectors)*b],'inconsistent FAT copies')
 off=(r+n*sectors)*b
 idx=off+((entries*32+b-1)//b)*b
 def get(directory,name):
  row,=[directory[i:i+32] for i in range(0,len(directory),32) if directory[i:i+11]==name]
  block,length=struct.unpack_from('<HI',row,26)
  seen=set()
  buf=bytearray()
  while block<0xff8:
   at=idx+(block-2)*s*b
   require(block>=2 and block not in seen and at+s*b<=len(data),'invalid FAT cluster')
   seen.add(block)
   buf.extend(data[at:at+s*b])
   pair=struct.unpack_from('<H',fat,block*3//2)[0]
   block=(pair>>4) if (block&1) else (pair&4095)
  return buf[:length] if length else buf
 return get(get(get(data[off:idx],b'EFI        '),b'BOOT       '),b'BOOTX64 EFI')
build='b76af168dd48ec9fbed5582053f9ed7c1940cc90'
iso=live/'RenkuOS-N150-BCS0-Live.iso'
with iso.open('rb') as fd, mmap.mmap(fd.fileno(),0,access=mmap.ACCESS_READ) as raw:
 require(len(raw)==323813376 and digest(raw)=='e09c4491c7289b1276c334e5c1e34c3055c5450bb49eaa4bc766807bd960d0ad','ISO')
 print('ISO',len(raw),digest(raw))
 def evidence(name):
  require(name.startswith('out/'),'prefix')
  name=name[4:]
  return ((ev if (ev/name).is_file() else live)/name).read_bytes()
 for f in ('CP37D-BCS0-RESULT.txt','BCS0-BUILD.txt',iso.name+'.sha256'):
  require((ev/f).read_bytes()==(live/f).read_bytes(),f)
 live_count=manifest((live/'SHA256SUMS').read_bytes(),evidence)
 require(live_count==162,'Live entries')
 print('LIVE_MANIFEST',live_count)
 total=0
 for n in ('components/OUTPUTS','components/HOST','components/media/MEDIA','components/media/PLAYER','components/media/DECODER','iris/IRIS','mesa/MESA','direct/DIRECT','desktop/private-object','desktop/desktop-elf'):
  p=native/('native-'+n+'.sha256')
  total+=manifest(p.read_bytes(),lambda x:(p.parent/x).read_bytes())
 require(total==86,'native entries')
 print('NATIVE_MANIFESTS',total)
 for p,expected in ((window/'SHA256SUMS',7),(window/'clips/SHA256SUMS',14)):
  window_count=manifest(p.read_bytes(),lambda x:(p.parent/x).read_bytes())
  require(window_count==expected,'window entries')
  print('WINDOW_MANIFEST',window_count)
 loader=fatboot(raw)
 require(digest(loader)=='f29ca7f3854aba0dd749dd1654a4d6dee3d501c93604009f86d5217bfdf4b314','EFI')
 print('EFI',len(loader),digest(loader))
 bfs=BFS(raw)
 def path(name):
  i=bfs.root
  for seg in name.split('/'):i=bfs.directory(i)[seg]
  return i
 pkgs=bfs.directory(path('system/packages'))
 ino,=[i for name,i in pkgs.items() if name.startswith('haiku-') and name.endswith('.hpkg')]
 hp=Package(bfs.stream(ino))
 listing=(ev/'package-static/HPKG-PATHS.txt').read_text().splitlines()
 require(len(listing)==len(hp.entries)==3735 and set(listing)==set(hp.entries),'paths')
 k=hp.file('kernel_x86_64')
 require(digest(k)=='5dd71e3cbea88989fbfec6b0a33e3ceb9a3c10ec4f43e468819ce3122e8b8eca' and b'N150_BEFORE_SHUTDOWN' in k,'kernel')
 print('KERNEL',digest(k),'early-stop marker present')
 count=0
 for p in (ev/'native').iterdir():
  if p.read_bytes()[:4]!=b'\x7fELF': continue
  member,=[x for x,v in hp.entries.items() if x.endswith('/'+p.name) and 14 not in v]
  require(p.read_bytes()==hp.file(member),member)
  count+=1
 require(count==11,'ELF count')
 desktop_count=manifest((ev/'native/DESKTOP-RUN.sha256').read_bytes(),hp.file)
 require(desktop_count==2,'desktop entries')
 print('ELF_EXACT',count,'DESKTOP',desktop_count)
 va=json.loads((ev/'VA-STAGED.json').read_text())
 require(va['candidate']==build,'VA build')
 for name,pin in va['sha256'].items():require(digest(hp.file(name))==pin,name)
 for name,target in va['aliases'].items():require(hp.entries[name][14]==target,name)
 require((len(va['sha256']),len(va['aliases']))==(36,5),'VA entries')
 print('VA_EXACT',len(va['sha256']),'ALIASES',len(va['aliases']))
 def suite(n):return hp.file('data/n150-test/'+n)
 lines=suite('BUILD.txt').splitlines(keepends=True)
 require(lines[0].strip().decode()==build,'suite SHA')
 ns=manifest(b''.join(lines[2:]),suite)
 ni=manifest(suite('SHA256SUMS'),suite)
 require((ns,ni)==(17,15),'suite entries')
 print('SUITE_BUILD_HASHES',ns,'INNER',ni)
 require(suite('N150-Run.sh')==(src/'experiments/run002/app_server/N150-Run.sh').read_bytes(),'runner')
 boot=bfs.stream(path('home/config/settings/boot/UserBootscript'))
 settings=bfs.stream(path('home/config/settings/kernel/drivers/kernel'))
 require(b'N150 GPU Test' in boot and b'syslog_max_size 8388608' in settings,'boot')
 print('BOOT_SCRIPT',digest(boot),'settings',digest(settings))
 for pre in ('BCS0','USER'):
  report=(ev/(pre+'-QEMU-GUEST-REPORT.txt')).read_bytes()
  check=(ev/(pre+'-QEMU-VERIFY.log')).read_text()
  require(digest(report) in check and 'M2_GUEST_BUILD='+build in check and b'candidate_execution=NOT_RUN' in report and b'dma_transition=NOT_STARTED gpu_submission=NONE' in report,'guest report')
 probes=(ev/'USER-QEMU-PROBES.txt').read_bytes()
 require(digest(probes) in check and len(re.findall(rb'^end=',probes,re.M))==13 and len(re.findall(rb'^end=\S+ rc=0$',probes,re.M))==13 and b'rgb_pixels=1740800 bad_rgb=0' in probes,'probes')
 print('QEMU_CI_REPORTS 2 PROBES 13 GPU=NOT_RUN QEMU_RERUN=NO')
