"""Run with UnrealEditor-Cmd -run=pythonscript on the consolidated game content."""
import json
import pathlib
import unreal as u

root = pathlib.Path(u.Paths.project_dir())
registry = u.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
opts = u.AssetRegistryDependencyOptions(True, True, True, True, True)
assets = {str(a.package_name): a for a in registry.get_assets_by_path('/Game', True)}
report = dict(packages=len(assets), outside=[], missing=[], failed=[], maps=[], loaded=0, blueprints=0)
for path, info in sorted(assets.items()):
    if not path.startswith('/Game/ProjectMorden/'):
        report['outside'].append(path)
    for item in registry.get_dependencies(info.package_name, opts) or []:
        dep = str(item)
        if dep.startswith('/Game/') and dep not in assets:
            report['missing'].append([path,dep])
    if str(info.asset_class_path.asset_name) == 'World':
        report['maps'].append(path)
        continue
    obj = u.load_asset(path)
    if not obj:
        report['failed'].append(path)
        continue
    report['loaded'] += 1
    if isinstance(obj, u.Blueprint):
        u.BlueprintEditorLibrary.compile_blueprint(obj)
        report['blueprints'] += 1
for path in report['maps']:
    if not u.EditorLoadingAndSavingUtils.load_map(path):
        report['failed'].append(path)
out = root / 'Saved' / 'project_content_check.json'
out.write_text(json.dumps(report, indent=2), encoding='utf-8')
assert assets and not (report['failed'] or report['missing'] or report['outside']), str(out)
u.log('CONTENT_CHECK PASS')
