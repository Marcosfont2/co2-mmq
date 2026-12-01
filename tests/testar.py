import csv
from pathlib import Path
import subprocess
import tempfile
import unittest

RAIZ = Path(__file__).resolve().parents[1]

class AjustesTest(unittest.TestCase):
    def executar(self, valores, argumento=None):
        pasta = tempfile.TemporaryDirectory()
        self.addCleanup(pasta.cleanup)
        raiz = Path(pasta.name)
        (raiz / 'data').mkdir()
        (raiz / 'data/co2_anual.csv').write_text('ano,t,co2_ppm\n' + ''.join(
            f'{2000+i},{i+1},{y}\n' for i, y in enumerate(valores)))
        comando = [str(RAIZ / 'bin/ajustes')]
        if argumento is not None:
            comando.append(str(argumento))
        processo = subprocess.run(comando, cwd=raiz, capture_output=True, text=True)
        return raiz, processo

    def ler(self, raiz, arquivo):
        with (raiz / 'resultados' / arquivo).open() as arq:
            return list(csv.DictReader(arq))

    def test_seis_modelos_e_quadratico(self):
        raiz, processo = self.executar([2+3*t+0.5*t*t for t in range(1, 8)])
        self.assertEqual(processo.returncode, 0, processo.stderr)
        resumo = {r['modelo']: r for r in self.ler(raiz, 'resumo_ajustes.csv')}
        self.assertEqual(len(resumo), 6)
        for chave, esperado in [('a', 2), ('b', 3), ('c', .5), ('R2_original', 1)]:
            self.assertAlmostEqual(float(resumo['quadratico'][chave]), esperado)
        previsoes = self.ler(raiz, 'previsoes.csv')
        self.assertEqual(len(previsoes), 60)
        for linha in previsoes:
            if linha['modelo'] == 'quadratico':
                t = float(linha['t'])
                self.assertAlmostEqual(float(linha['y_previsto']), 2+3*t+.5*t*t)

    def test_exemplo_aula_e_geometrico(self):
        raiz, processo = self.executar([3, 5, 6, 8], 2)
        self.assertEqual(processo.returncode, 0, processo.stderr)
        resumo = {r['modelo']: r for r in self.ler(raiz, 'resumo_ajustes.csv')}
        self.assertAlmostEqual(float(resumo['exponencial']['R2_aula']), .9571437701)
        exp = self.ler(raiz, 'tabela_exponencial.csv')
        geo = self.ler(raiz, 'tabela_geometrico.csv')
        for a, b in zip(exp[:-1], geo[:-1]):
            self.assertAlmostEqual(float(a['y_ajustado']), float(b['y_ajustado']))
        for nome in resumo:
            tabela = self.ler(raiz, f'tabela_{nome}.csv')
            soma = tabela[-1]
            self.assertEqual(soma['ano'], 'SOMA')
            self.assertAlmostEqual(float(soma['SQReg_aula'])/float(soma['SQTot_aula']), float(resumo[nome]['R2_aula']))
        self.assertEqual(len(self.ler(raiz, 'previsoes.csv')), 12)

    def test_csv_malformado_e_falha_saida(self):
        for conteudo in ['ano,t,co2_ppm\n2000,,1,3\n2001,2,5,\n2002,3,8\n',
                         'cabecalho errado\n2000,1,3\n2001,2,5\n2002,3,8\n']:
            raiz, _ = self.executar([3, 5, 8])
            (raiz / 'data/co2_anual.csv').write_text(conteudo)
            processo = subprocess.run([str(RAIZ / 'bin/ajustes')], cwd=raiz, capture_output=True)
            self.assertNotEqual(processo.returncode, 0)
        raiz, _ = self.executar([3, 5, 8])
        (raiz / 'resultados/resumo_ajustes.csv').unlink()
        (raiz / 'resultados/resumo_ajustes.csv').mkdir()
        processo = subprocess.run([str(RAIZ / 'bin/ajustes')], cwd=raiz, capture_output=True)
        self.assertNotEqual(processo.returncode, 0)

    def test_entradas_invalidas(self):
        for valores, argumento in [([], None), ([3,3,3], None), ([0.1]*7, None), ([1,-2,3], None), ([1,2], None), ([1,2,4], '2x'), ([1,2,4], 0)]:
            with self.subTest(valores=valores, argumento=argumento):
                _, processo = self.executar(valores, argumento)
                self.assertNotEqual(processo.returncode, 0)
                self.assertTrue(processo.stderr)

class LimpezaTest(unittest.TestCase):
    def test_tratamento_mensal(self):
        completo = ''.join(f'2000 {m} 2000.5 {300+m} 0 -1 -9.99 -0.99\n' for m in range(1, 13))
        casos = [(completo, True), (completo + '2000 1 2000.5 -99\n', False),
                 ('2000 13 2000.5 300\n', False), ('linha inválida\n', False), ('', False)]
        for texto, sucesso in casos:
            with self.subTest(texto=texto), tempfile.TemporaryDirectory() as pasta:
                raiz = Path(pasta)
                (raiz / 'data/raw').mkdir(parents=True)
                (raiz / 'data/raw/co2_mm_mlo.txt').write_text(texto)
                processo = subprocess.run([str(RAIZ / 'bin/limpar_dados')], cwd=raiz,
                                          text=True, capture_output=True)
                self.assertEqual(processo.returncode == 0, sucesso, processo.stderr)
                if sucesso:
                    with (raiz / 'data/co2_anual.csv').open() as arq:
                        linha = list(csv.DictReader(arq))[0]
                    self.assertEqual(float(linha['co2_ppm']), 306.5)

if __name__ == '__main__':
    unittest.main()
