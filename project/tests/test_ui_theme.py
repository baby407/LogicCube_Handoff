import copy
import importlib.util
import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('theme', ROOT/'tools/generate_ui_theme.py')
theme = importlib.util.module_from_spec(spec)
spec.loader.exec_module(theme)

class ThemeTests(unittest.TestCase):
    def setUp(self):
        self.design = json.loads((ROOT/'design/logiccube-ui.json').read_text(encoding='utf-8'))

    def test_current_export_is_reproducible(self):
        current = theme.header(theme.validate(self.design))
        self.assertEqual(current, (ROOT/'LogicCube_main/ui_theme.h').read_text(encoding='utf-8'))
        reordered = copy.deepcopy(self.design)
        for group in ('colors', 'layout', 'font'):
            reordered[group] = dict(reversed(list(reordered[group].items())))
        self.assertEqual(current, theme.header(theme.validate(reordered)))

    def test_rgb565_channel_edges(self):
        for value, expected in [('#FFFFFF',65535),('#000000',0),('#FF0000',0xF800),('#00FF00',0x07E0),('#0000FF',0x001F)]:
            self.assertEqual(theme.rgb565(value), expected)

    def test_unknown_fields_cannot_change_hardware(self):
        self.design['gpio'] = {'OK':13}
        with self.assertRaises(ValueError): theme.validate(self.design)

    def test_malformed_or_unsupported_values(self):
        cases = [('schemaVersion',None,2),('target','width',320),('target','height',320.0),
                 ('colors','accent','red'),('colors','accent','#00FFFF;code'),
                 ('layout','margin',True),('layout','margin',100),('font','nameScale',5),('font','metaScale',2)]
        for group,key,value in cases:
            with self.subTest(group=group,key=key,value=value):
                d=copy.deepcopy(self.design)
                if key is None: d[group]=value
                else: d[group][key]=value
                with self.assertRaises(ValueError): theme.validate(d)

    def test_valid_individual_numbers_can_still_overlap(self):
        self.design['layout'].update(homeTop=52,homeRowHeight=42,homeRowGap=8)
        with self.assertRaisesRegex(ValueError,'Home rows'): theme.validate(self.design)
        self.setUp()
        self.design['layout'].update(listTop=78,listRowHeight=64,listRowGap=8,footerHeight=36)
        with self.assertRaisesRegex(ValueError,'Scan rows'): theme.validate(self.design)

if __name__ == '__main__': unittest.main()
