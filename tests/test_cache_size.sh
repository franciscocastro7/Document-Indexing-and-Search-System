#!/bin/bash

output_file="tests/resultados_cache.txt"

echo "Teste de impacto da cache com -s (keyword 'praia')" > "$output_file"

for cache in 10 50 100; do
    echo "Inicializando servidor com cache $cache..."
    ./bin/dserver ../dataset/ $cache &
    SERVER_PID=$!
    sleep 1

    # Indexar todos os documentos
    for file in ../dataset/*.txt; do
        ./bin/dclient -a "Doc" "Autor" 2024 "$file"
    done

    # Medir tempo de execução da pesquisa
    start=$(date +%s%3N)
    ./bin/dclient -s "praia" > /dev/null
    end=$(date +%s%3N)
    duration=$((end - start))
    echo "Cache size: $cache" >> "$output_file"
    echo "Tempo: $duration ms" >> "$output_file"

    ./bin/dclient -f
    wait $SERVER_PID
done

cat "$output_file"

