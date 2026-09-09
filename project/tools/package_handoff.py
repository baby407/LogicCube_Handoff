"""Archive the available LogicCube work and explicitly named user references.

No upload, external service or firmware action. Verify every archived file's SHA-256.
"""
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path, PurePosixPath
import zipfile

ROOT = Path(__file__).resolve().parents[1]
CACHE = Path('C:/Users/yjs10/.codex/visualizations/2026/09/07/01a07bad-b9d5-7810-bb62-7acf1545e7b5')
PREFIX = 'LogicCube_Handoff/'

def digest_file(path):
    h = hashlib.sha256()
    with path.open('rb') as f:
        while chunk := f.read(1024*1024): h.update(chunk)
    return h.hexdigest()

def main():
    destination = ROOT/'exports'
    destination.mkdir(exist_ok=True)
    archive = destination/'LogicCube_All_Work_2026-09-07.zip'
    temporary = archive.with_suffix('.zip.part')
    entries = []
    missing = []
    names = set()

    def add(source, relative, category, required=True):
        source = Path(source)
        if not source.is_file():
            missing.append(str(source))
            if required: raise FileNotFoundError(source)
            return
        if source.is_symlink(): raise ValueError(f'Unexpected symlink: {source}')
        name = PREFIX + PurePosixPath(relative).as_posix()
        assert '..' not in PurePosixPath(name).parts and name not in names
        names.add(name)
        entries.append((source, name, category))

    def add_tree(base, relative, category):
        assert base.is_dir(), base
        for source in sorted(base.rglob('*')):
            if source.is_file() and '__pycache__' not in source.parts and source.suffix != '.pyc':
                add(source, str(PurePosixPath(relative)/source.relative_to(base).as_posix()), category)

    for folder in ('LogicCube_main','design','docs','tools','tests','output','sketch_may7a'):
        add_tree(ROOT/folder, 'project/'+folder,
                 'legacy_workspace_reference' if folder=='sketch_may7a' else 'project_work')
    for folder in ('logiccube-build','logiccube-link-check','logiccube-ui-final','logiccube-ui-host','logiccube-ui-v41'):
        add_tree(CACHE/folder, 'build_snapshots/'+folder, 'build_or_test_snapshot')
    for name in ('START_HERE.md','AI_SYSTEM_PROMPT_KO.md','AI_FIRST_MESSAGE_KO.md','CURRENT_STATE.md','BUILD_ENVIRONMENT.md'):
        add(ROOT/'docs/handoff'/name, name, 'new_handoff_document')

    add('C:/Users/yjs10/.codex/attachments/47e7a849-37ce-4175-b35e-7a3408a3e0df/pasted-text.txt',
        'references/user-original-instructions.md', 'user_provided_reference')
    add('C:/Users/yjs10/.codex/attachments/a8eeefbd-d347-40d0-80d7-317fb26856b7/pasted-text.txt',
        'references/upload-log.txt', 'user_provided_reference')
    image_ids = [
        ('f6d12856-b6da-418c-a74a-8456a9de368d','01-wiring-breadboard'),
        ('59e71e81-d335-4fcd-8095-9008161a1d07','02-lcd-connector'),
        ('2a5a764d-79f8-4091-8167-da5da7221858','03-esp32-board'),
        ('0b5a427d-e850-4683-885b-33e98289af08','04-wiring-overview'),
        ('c9b1c0be-3a16-4d07-982e-16161a1228d1','05-white-screen'),
        ('09c8dfb5-5f40-4696-b3eb-4e2fcfc9dff5','06-approved-ui-concept')]
    for image_id,label in image_ids:
        add(f'C:/Users/yjs10/AppData/Local/Temp/codex-clipboard-{image_id}.png',
            f'references/images/{label}.png', 'user_provided_reference')
    add('C:/Users/yjs10/Downloads/KakaoTalk_20260907_213352572.mp4',
        'references/video/KakaoTalk_20260907_213352572.mp4', 'user_provided_reference')
    add('C:/Users/yjs10/AppData/Local/arduino/sketches/94B9ED5013DC8EDB16472D4428EBD301/compile_commands.json',
        'environment/compile_commands.original.json', 'original_build_environment')

    # Confirm that the current firmware is the exact source set previously built.
    report=json.loads((ROOT/'output/ui-redesign/build-verification.json').read_text(encoding='utf-8'))
    for name,expected in report['sources'].items():
        assert digest_file(ROOT/'LogicCube_main'/name)==expected, f'Source changed since build: {name}'
    total=sum(p.stat().st_size for p,_,_ in entries)
    print(f'Packaging {len(entries)} source entries, {total/1024**2:.1f} MiB', flush=True)
    records=[]
    with zipfile.ZipFile(temporary,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=6,allowZip64=True) as z:
        for index,(source,name,category) in enumerate(entries,1):
            record={'path':name[len(PREFIX):],'category':category,'source_path':str(source),
                    'bytes':source.stat().st_size,'sha256':digest_file(source)}
            z.write(source,name)
            records.append(record)
            if index%200==0 or index==len(entries): print(f'Archived {index}/{len(entries)}',flush=True)
        manifest={'package':'LogicCube development handoff','created_at_utc':datetime.now(timezone.utc).isoformat(),
            'content_file_count':len(records),'uncompressed_content_bytes':total,
            'exclusions':['Python __pycache__/*.pyc','The package output itself','Installed SDK/runtime/application distributions','Account credentials and service internals'],
            'missing_references':missing,'self_hash_note':'MANIFEST.json excludes itself; the ZIP checksum is stored alongside the archive.',
            'files':records}
        z.writestr(PREFIX+'MANIFEST.json',json.dumps(manifest,ensure_ascii=False,indent=2).encode('utf-8'))
    print('Verifying archive CRC and every content SHA-256...',flush=True)
    with zipfile.ZipFile(temporary) as z:
        assert len(z.namelist())==len(records)+1
        assert len(set(z.namelist()))==len(z.namelist())
        for record in records:
            h=hashlib.sha256()
            with z.open(PREFIX+record['path']) as f:
                while chunk:=f.read(1024*1024): h.update(chunk)
            assert h.hexdigest()==record['sha256'],record['path']
        assert json.loads(z.read(PREFIX+'MANIFEST.json').decode('utf-8'))==manifest
    temporary.replace(archive)
    digest=digest_file(archive)
    archive.with_suffix('.zip.sha256').write_text(digest+'  '+archive.name+'\n',encoding='ascii')
    result={'result':'PASS','archive':str(archive),'zip_entries':len(records)+1,'bytes':archive.stat().st_size,
            'sha256':digest,'missing_references':missing,'verification':'All contents read back with CRC and SHA-256 validation'}
    archive.with_suffix('.verification.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
    print(json.dumps(result,ensure_ascii=False),flush=True)

if __name__=='__main__': main()
