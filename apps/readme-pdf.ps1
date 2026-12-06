if (-Not (Get-Command "pandoc" -ErrorAction SilentlyContinue)) {
    Write-Warning "install pandoc!"
    exit 1
}

$items = @(
    "./README.md",
    "./docs/isa.md",
    "./docs/assembler-disassembler.md",
    "./docs/project-development.md",
    "./TODO.md"
)
$outputs = @()

$idx = 0
$Activity = "Rendering PDF"

$output_filepath = "./REPORT.pdf"

Write-Host -ForegroundColor Cyan @"
pandoc `
    -s --toc --toc-depth=4 `
    --resource-path "./docs" `
    --variable=geometry:margin=0.5in `
    $items `
    -o $output_filepath
"@
#    --variable=geometry:margin=1in `
#    --variable=geometry:landscape `
pandoc `
    -s --toc --toc-depth=4 `
    --resource-path "./docs" `
    --variable=geometry:margin=0.5in `
    $items `
    -o $output_filepath

Write-Host -ForegroundColor Green "Done, output at '$output_filepath'"
