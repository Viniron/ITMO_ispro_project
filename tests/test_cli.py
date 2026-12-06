import argparse
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

FIXTURES = Path(__file__).resolve().parent / "fixtures"
failures = 0


def read_bmp(path: Path) -> tuple[tuple[int, int], list[bytes]]:
    """Возвращает размер и строки пикселей 24 бита BGR в порядке top-down"""
    data = path.read_bytes()
    if len(data) < 54 or data[:2] != b"BM":
        raise ValueError(f"{path.name}: invalid BMP header")

    offset = struct.unpack_from("<I", data, 10)[0]
    header_size, width, height, planes, depth, compression = struct.unpack_from(
        "<IiiHHI", data, 14
    )
    if header_size < 40 or width <= 0 or height == 0:
        raise ValueError(f"{path.name}: invalid BMP dimensions or header size")
    if (planes, depth, compression) != (1, 24, 0):
        raise ValueError(f"{path.name}: expected an uncompressed 24-bit BMP")

    row_bytes = width * 3
    stride = (row_bytes + 3) & ~3
    if offset < 14 + header_size or offset + abs(height) * stride > len(data):
        raise ValueError(f"{path.name}: invalid or truncated BMP pixel data")

    rows = [
        data[start : start + row_bytes]
        for start in range(offset, offset + abs(height) * stride, stride)
    ]
    if height > 0:
        rows.reverse()
    return (width, abs(height)), rows


def run(
    binary: Path, workdir: Path, *arguments: str | Path
) -> subprocess.CompletedProcess[str]:
    """Выполняет процесс и возвращает результат после завершения или таймаута"""
    return subprocess.run(
        [binary, *arguments],
        cwd=workdir,
        capture_output=True,
        text=True,
        timeout=10,
    )


def check(condition: bool, message: str) -> None:
    """Обрабатывает результат теста"""
    global failures
    if not condition:
        print(f"FAIL: {message}")
        failures += 1


def test_positive_cases(binary: Path, workdir: Path) -> None:
    """
    Вызывается наложение на base.bmp вотермарок разных размеров: меньшей, равной, большей.
    Размер и байты должны совпасть с ожидаемыми.
    """
    base = workdir / "base.bmp"

    for name in ("same", "small", "large"):
        mark = workdir / f"mark_{name}.bmp"
        output = workdir / f"output_{name}.bmp"
        result = run(binary, workdir, base, mark, output)
        if result.returncode != 0:
            check(
                False,
                f"{name} mark: expected exit 0, got {result.returncode} "
                f"(stderr: {result.stderr.strip()!r})",
            )
            continue

        try:
            actual_size, actual_rows = read_bmp(output)
            expected_size, expected_rows = read_bmp(workdir / f"expected_{name}.bmp")
        except (OSError, ValueError) as error:
            check(False, f"{name} mark: {error}")
        else:
            check(
                actual_size == expected_size,
                f"{name} mark: expected size {expected_size}, got {actual_size}",
            )
            check(
                actual_rows == expected_rows,
                f"{name} mark: output pixels differ from expected",
            )


def test_negative_cases(binary: Path, workdir: Path) -> None:
    """Проверяются сценарии, когда программа должна выдать ошибку"""
    base = workdir / "base.bmp"
    small_mark = workdir / "mark_small.bmp"
    output = workdir / "output_image.bmp"
    missing = workdir / "missing.bmp"
    invalid = workdir / "invalid.bmp"
    invalid.write_bytes(b"not a BMP")
    unavailable_output = workdir / "missing_directory" / "output.bmp"

    error_cases = [
        ("no arguments", ()),
        ("too many arguments", (base, small_mark, output, "extra")),
        ("empty source", ("", small_mark, output)),
        ("empty watermark", (base, "", output)),
        ("empty output", (base, small_mark, "")),
        ("missing source", (missing, small_mark, output)),
        ("missing watermark", (base, missing, output)),
        ("invalid source BMP", (invalid, small_mark, output)),
        ("invalid watermark BMP", (base, invalid, output)),
        (
            "unavailable output path",
            (base, small_mark, unavailable_output),
        ),
    ]
    for label, arguments in error_cases:
        result = run(binary, workdir, *arguments)
        check(
            result.returncode > 0,
            f"{label}: expected a positive exit code, got {result.returncode}",
        )


def main() -> int:
    """Сообщает код возврата, это нужно, чтобы отслеживать, прошли тесты или нет."""

    parser = argparse.ArgumentParser(description="Run CLI checks for bmpwatermark")
    parser.add_argument("binary", type=Path, help="path to the bmpwatermark executable")
    args = parser.parse_args()
    binary = args.binary.resolve()

    try:
        with tempfile.TemporaryDirectory(prefix="bmpwatermark-cli-") as directory:
            workdir = Path(directory)
            for fixture in FIXTURES.glob("*.bmp"):
                shutil.copyfile(fixture, workdir / fixture.name)
            test_positive_cases(binary, workdir)
            test_negative_cases(binary, workdir)
    except (OSError, subprocess.TimeoutExpired) as error:
        parser.exit(1, f"FAIL: {error}\n")

    if failures:
        print(f"{failures} CLI check(s) failed")
        return 1
    print("All CLI tests passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
