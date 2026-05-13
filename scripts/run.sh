#!/usr/bin/env bash
set -euo pipefail

CONTAINER_NAME="vcf-db"
VCF_FILE="${1:-data/sample.vcf}"
THREADS="${2:-4}"

if ! docker ps --format '{{.Names}}' | grep -q "^${CONTAINER_NAME}$"; then
    echo "Starting PostgreSQL container..."
    docker run -d --name "${CONTAINER_NAME}" \
        -e POSTGRES_PASSWORD=secret \
        -e POSTGRES_DB=variants \
        -p 5432:5432 postgres:15
    sleep 3
fi

export VCF_DB_HOST=localhost
export VCF_DB_PORT=5432
export VCF_DB_NAME=variants
export VCF_DB_USER=postgres
export VCF_DB_PASSWORD=secret

./build/vcf_importer --vcf "${VCF_FILE}" --threads "${THREADS}"
