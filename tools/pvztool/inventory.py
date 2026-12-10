"""Static inventory. Expressions are evidence candidates, not proven I/O."""
import ast
import hashlib
import json
import re
import subprocess
from pathlib import Path
from .paths import ROOT, TOOLS

def generate():
    migration=json.loads((TOOLS/'migration.json').read_text(encoding='utf-8'))
    moved={row['current']:row for row in migration['files']}
    sources=[]
    for directory in [TOOLS,ROOT/'archive',ROOT/'research/scripts']:
        sources.extend(p for p in directory.rglob('*.py') if '__pycache__' not in p.parts and 'build' not in p.parts)
    # Search source and documentation text without executing any of it.
    tracked=subprocess.check_output(['git','-C',str(ROOT),'ls-files','-z']).decode().strip('\0').split('\0')
    reference_files={ROOT/rel for rel in tracked if Path(rel).suffix in {'.py','.sh','.md','.txt'} }
    reference_files.update(sources)
    references={}
    for path in sorted(reference_files):
        if not path.is_file():continue
        text=path.read_text(encoding='utf-8-sig',errors='replace')
        rel=path.relative_to(ROOT).as_posix()
        for line_no,line in enumerate(text.splitlines(),1):
            for name in set(re.findall(r'(?<![\w])([A-Za-z_][A-Za-z0-9_]*\.py)',line)):
                references.setdefault(name,[]).append({'file':rel,'line':line_no,
                    'kind':'documentation' if path.suffix=='.md' else 'code-text',
                    'context':'archive' if rel.startswith('archive/') else 'research' if rel.startswith('research/') else 'working-tree'})
    result=[]
    for path in sorted(set(sources)):
        rel=path.relative_to(ROOT).as_posix();text=path.read_text(encoding='utf-8-sig')
        record={'path':rel,'sha256':hashlib.sha256(path.read_bytes()).hexdigest(),
                'migration':moved.get(rel),'imports':[],'io_candidates':[],
                'filename_references':[x for x in references.get(path.name,[]) if x['file']!=rel],
                'replacement':None,'source_mutation_status':'historical rewrite' if rel.startswith('archive/legacy_scripts/') else 'not established by static scan; consult io_candidates','execution_status':'not executed by inventory'}
        if rel.startswith('archive/snapshots/'):record['role']='historical-snapshot';record['replacement']='current production tool; keep snapshot for provenance'
        elif rel.startswith('archive/'):record['role']='historical-rewrite';record['replacement']='current source in Git; never replay patch history'
        elif rel.startswith('research/'):record['role']='research-probe';record['replacement']='none established; retain reverse-engineering evidence'
        elif 'pvztool/formats/' in rel:record['role']='format-library'
        elif 'pvztool/animation/' in rel:record['role']='animation-pipeline'
        elif text.startswith('"""Compatibility entry;'):record['role']='compatibility-entry';record['replacement']=text.split('implementation: ',1)[1].split('."""',1)[0]
        elif path.name.startswith(('test_','verify_','check_')):record['role']='validation-or-test'
        elif 'host_probe' in rel:record['role']='host-probe'
        elif path.name in {'pvz.py','cli.py','paths.py','inventory.py','__main__.py','__init__.py'}:record['role']='tool-infrastructure'
        else:record['role']='retained-tool-needs-further-review'
        try:
            tree=ast.parse(text);record['summary']=(ast.get_docstring(tree) or '')[:1200]
            for node in ast.walk(tree):
                if isinstance(node,ast.Import):record['imports'].extend(a.name for a in node.names)
                elif isinstance(node,ast.ImportFrom):record['imports'].append('.'*node.level+(node.module or ''))
                if not isinstance(node,ast.Call):continue
                func=ast.unparse(node.func)
                if func in {'open','io.open'} or func.endswith(('.read_text','.read_bytes','.write_text','.write_bytes','.save','.replace','.rename','.unlink')):
                    record['io_candidates'].append({'line':node.lineno,'expression':ast.unparse(node)[:320],
                         'note':'static expression; targets and effects may depend on runtime values'})
            record['imports']=sorted(set(record['imports']))
        except SyntaxError as ex:record['parse_error']=str(ex)
        result.append(record)
    output={'schema':1,'scope':'static inventory; imports, textual references and I/O expressions do not establish complete runtime behavior',
            'counts':{'python_files':len(result),'root_python_files':len(list(TOOLS.glob('*.py')))},'tools':result}
    path=TOOLS/'catalog.json';path.write_text(json.dumps(output,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    print(json.dumps(output['counts']));print(path)
