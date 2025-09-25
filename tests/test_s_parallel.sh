#!/bin/bash

output_file="tests/resultados_s.txt"

echo "Teste de paralelismo com -s (pesquisa 'praia')" > "$output_file"

# Indexar todos os ficheiros do dataset
for file in ../dataset/*.txt; do
    ./bin/dclient -a "Doc" "Autor" 2024 "$file"
done

# Testar com diferentes números de processos
for n in 1 2 4 8; do
    start=$(date +%s%3N)
    ./bin/dclient -s "praia" $n > /dev/null
    end=$(date +%s%3N)
    duration=$((end - start))
    echo "$n processos: $duration ms" >> "$output_file"
done

cat "$output_file"

