if (-Not (Get-Command "pandoc" -ErrorAction SilentlyContinue)) {
    Write-Warning "install pandoc!"
    exit 1
}

$items = (Get-ChildItem -Recurse -File -Filter "*.md" | Resolve-Path -Relative)

$idx = 0
$Activity = "Rendering PDF"
foreach ($item in $items) {
    $PercentComplete = ($idx / $items.Count * 100)
    $Status = "$idx / $($items.Count) - $item @ $PercentComplete%"
    Write-Progress -Activity $Activity -Status $Status -PercentComplete $PercentComplete
    $idx += 1

    # work goes here
    $filepath = $item
    $filename = [IO.Path]::GetFileNameWithoutExtension($filepath)
    pandoc "$filepath" `
        --from=gfm --to=pdf --standalone --mathjax --toc-depth=4 `
        --resource-path "./docs" `
        --output "build/$filename.pdf"
    if (0 -ne $LASTEXITCODE) {
        Write-Warning "failed on '$filename'"
        exit $LASTEXITCODE
    }
}
