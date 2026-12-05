#!/bin/bash
# Uso: ./testar.sh <pasta com t1.simples..t12.simples e t1.mvs..t12.mvs de referencia>
# Compila o compilador, roda todos os testes e compara com as referencias.
# Os arquivos da pasta de testes NAO sao alterados (tudo roda numa copia).
PROJ="$(cd "$(dirname "$0")" && pwd)"
TESTES="${1:-$PROJ/testes}"
[ -d "$TESTES" ] || { echo "Pasta de testes nao encontrada: $TESTES"; exit 1; }
cd "$PROJ" && make > /dev/null 2>&1
[ -x ./simples ] || { echo "Falha ao compilar (rode 'make' para ver o erro)"; exit 1; }
TMP="$(mktemp -d)"; cp "$TESTES"/*.simples "$TMP"/ 2>/dev/null
for f in "$TESTES"/*.mvs; do [ -f "$f" ] && cp "$f" "$TMP/ref_$(basename "$f")"; done
ok=0; total=0
for src in $(ls "$TMP"/*.simples | sort -V); do
  n=$(basename "$src" .simples); total=$((total+1))
  msg=$("$PROJ/simples" "$TMP/$n" 2>&1 >/dev/null); cod=$?
  if [ $cod -ne 0 ]; then
    [ -f "$TMP/$n.mvs" ] && sit="ERRO (mas deixou .mvs)" || sit="ABORTOU (erro de compilacao)"
    echo "$n: $sit -> $msg"
  elif [ -f "$TMP/ref_$n.mvs" ]; then
    if diff -q <(tr -d '\r' < "$TMP/$n.mvs") <(tr -d '\r' < "$TMP/ref_$n.mvs") >/dev/null; then
      echo "$n: IDENTICO ao .mvs de referencia"; ok=$((ok+1))
    else echo "$n: DIFERE da referencia"; diff <(tr -d '\r' < "$TMP/$n.mvs") <(tr -d '\r' < "$TMP/ref_$n.mvs") | head -5; fi
  else echo "$n: compilou (sem referencia)"; fi
done
echo; echo "Compilaram e conferem: $ok de $total (os testes de erro devem aparecer como ABORTOU)"
rm -rf "$TMP"