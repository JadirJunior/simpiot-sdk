# Como lançar uma versão

A versão fica em `library.properties` (Arduino), `library.json` (PlatformIO) e `src/simpiot/config.h` (`SIMPIOT_VERSION`). O script `scripts/version.py` mantém os três iguais, e o CI falha se não estiverem.

## Qual número usar ([SemVer](https://semver.org/lang/pt-BR/))

- **Correção** sem mudar a API: sobe o último número (`0.1.0` → `0.1.1`).
- **Recurso novo**: sobe o do meio (`0.1.1` → `0.2.0`).
- Enquanto a versão for `0.x`, mudança que quebra a API também sobe o do meio.

Uma versão publicada nunca é refeita nem apagada. Se saiu com erro, lance a próxima com a correção.

## Passo a passo

1. Durante o trabalho, anote cada mudança em `## [Não lançado]` no `CHANGELOG.md`.
2. Na `main`, com o CI verde:
   ```
   python scripts/version.py bump 0.2.0
   ```
   Isso troca o número nos três arquivos e transforma o "Não lançado" em `## [0.2.0] - data`.
3. Revise o CHANGELOG e faça o commit (`Versão 0.2.0`), depois o push.
4. Crie e envie a tag:
   ```
   git tag v0.2.0
   git push origin v0.2.0
   ```
5. A Action `Release` roda os testes, publica no PlatformIO e cria o release no GitHub com as notas do CHANGELOG. O Arduino Library Manager encontra a tag sozinho, em até uma hora.

## Configuração única

- **Secret `PLATFORMIO_AUTH_TOKEN`** (GitHub → Settings → Secrets and variables → Actions): gerado com `pio account token`. O pacote é publicado na organização `simpiot` do PlatformIO.
- **Arduino Library Manager:** a entrada é um PR em [arduino/library-registry](https://github.com/arduino/library-registry) adicionando a URL deste repositório ao `repositories.txt`. Depois de aceito, troque `library-manager: submit` por `update` no `.github/workflows/ci.yml`.
- Para conferir a versão a qualquer momento: `python scripts/version.py check`.
