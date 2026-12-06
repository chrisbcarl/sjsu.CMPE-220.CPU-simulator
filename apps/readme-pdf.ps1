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

pandoc `
    -s --toc --toc-depth=2 `
    --variable=geometry:margin=1in `
    --variable=geometry:landscape `
    --resource-path "./docs" `
    $items `
    -o $output_filepath


# foreach ($item in $items) {
#     $PercentComplete = ($idx / $items.Count * 100)
#     $Status = "$idx / $($items.Count) - $item @ $PercentComplete%"
#     Write-Progress -Activity $Activity -Status $Status -PercentComplete $PercentComplete
#     $idx += 1

#     # work goes here
#     $filepath = $item
#     $filename = [IO.Path]::GetFileNameWithoutExtension($filepath)
#     pandoc "$filepath" `
#         --from=gfm --to=pdf --standalone --mathjax --toc-depth=4 `
#         --variable=geometry:margin=1in `
#         --resource-path "./docs" `
#         --output "build/$filename.pdf"
#     if (0 -ne $LASTEXITCODE) {
#         Write-Warning "failed on '$filename'"
#         exit $LASTEXITCODE
#     }
#     $outputs += @("build/$filename.pdf")
# }

Write-Host -ForegroundColor Green "Done, output at '$output_filepath'"
