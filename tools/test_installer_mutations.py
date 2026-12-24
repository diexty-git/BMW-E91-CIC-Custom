"""Run deliberate faults against installer tests; always restore original source."""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "packaging/installer/copie_scr.plain.sh"
CASES = [
    ("foreign slot guard", 'slots_preflight || { echo "FOREIGN_SLOT_NO_INSTALL"; exit 88; }',
     ': # deliberately bypass guard', "test_foreign_slot_preserved"),
    ("runtime rollback", 'rw || { echo REMOUNT_RW_FAIL_NO_CHANGE; restore_runtime; flush; exit 85; }',
     'rw || { echo REMOUNT_RW_FAIL_NO_CHANGE; flush; exit 85; }',
     "test_runtime_rollback_on_remount_failure"),
    ("unknown flash space", '[ -n "$FREE" ] || { echo EFS_FREE_UNKNOWN; exit 87; }',
     ': # deliberately bypass free-space guard', "test_unknown_flash_capacity"),
    ("flash snapshot rollback", 'SRC="$FLASH_BACKUP/CFW.$S"',
     'SRC="$FLASH_BACKUP/missing/CFW.$S"', "test_flash_write_failure_restores_verified_snapshot"),
    ("payload digest guard", '[ "$ACTUAL" = "$EXPECTED" ] || { echo "HASH_MISMATCH $F"; exit 81; }',
     ': # deliberately bypass digest comparison', "test_corrupted_payload_rejected"),
]

def run(test):
    return subprocess.run([sys.executable, "-m", "unittest", "-v",
                           "test_installer.InstallerTests." + test],
                          cwd=ROOT / "tests/host", capture_output=True, text=True)

def main():
    original = SCRIPT.read_bytes()
    source = original.decode("utf-8")
    for label, old, new, test in CASES:
        if source.count(old) != 1:
            raise RuntimeError("Mutation anchor not unique: " + label)
        baseline = run(test)
        if baseline.returncode or "Ran 1 test" not in baseline.stderr:
            raise RuntimeError("Baseline failed: " + baseline.stderr)
        try:
            SCRIPT.write_bytes(source.replace(old, new, 1).encode("utf-8"))
            result = run(test)
        finally:
            SCRIPT.write_bytes(original)
        if result.returncode != 1 or ("FAIL: " + test) not in result.stderr or "Ran 1 test" not in result.stderr:
            raise RuntimeError("Mutation not detected by assertion: " + label + "\n" + result.stderr)
        print("Detected:", label, flush=True)

if __name__ == "__main__":
    main()
