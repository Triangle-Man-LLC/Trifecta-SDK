#!/usr/bin/env bash
set -euo pipefail

# Build the C# bindings for the Trifecta SDK into a managed assembly.
#
# Usage: ./build_dotnet.sh [output.dll]
#
# The script uses whichever C# compiler is available, in this order:
#   1. mcs   (Mono C# compiler)
#   2. csc   (Roslyn)
#   3. dotnet (generates a temporary netstandard2.0 project)
#
# Notes:
# - The bindings use fixed-size buffers, so the compiler must allow unsafe code.
# - On Windows, pass -d:WINDOWS (csc/msbuild do this automatically for the
#   Windows TFM) so that the native library resolves to DriverTrifecta.dll.

cd "$(dirname "$0")"

OUTPUT="${1:-csharp/Trifecta.dll}"
SOURCES=(csharp/*.cs)

if command -v mcs >/dev/null 2>&1; then
    echo "=== Building C# bindings with mcs ==="
    mcs -unsafe -target:library "-out:${OUTPUT}" "${SOURCES[@]}"
elif command -v csc >/dev/null 2>&1; then
    echo "=== Building C# bindings with csc ==="
    csc -unsafe -target:library "-out:${OUTPUT}" "${SOURCES[@]}"
elif command -v dotnet >/dev/null 2>&1; then
    echo "=== Building C# bindings with dotnet ==="
    PROJECT_DIR="$(mktemp -d)"
    trap 'rm -rf "${PROJECT_DIR}"' EXIT
    cp "${SOURCES[@]}" "${PROJECT_DIR}/"
    cat > "${PROJECT_DIR}/Trifecta.csproj" <<EOF
<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <TargetFramework>netstandard2.0</TargetFramework>
    <AssemblyName>Trifecta</AssemblyName>
    <AllowUnsafeBlocks>true</AllowUnsafeBlocks>
    <EnableDefaultCompileItems>false</EnableDefaultCompileItems>
  </PropertyGroup>
  <ItemGroup>
    <Compile Include="*.cs" />
  </ItemGroup>
</Project>
EOF
    dotnet build "${PROJECT_DIR}/Trifecta.csproj" -c Release -o "${PROJECT_DIR}/bin"
    cp "${PROJECT_DIR}/bin/Trifecta.dll" "${OUTPUT}"
else
    echo "Error: no C# compiler found (tried mcs, csc, dotnet)." >&2
    exit 1
fi

echo "Built ${OUTPUT}"
