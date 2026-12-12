"""ABI-checked ctypes bridge. No numerical kernel is duplicated in Python."""

from __future__ import annotations

import ctypes as C
import os
import sys
from ctypes.util import find_library
from pathlib import Path

ABI_MAJOR = 1
ABI_MINOR = 0
REQUIRED_FEATURES = 0x7F


class LibraryNotFoundError(RuntimeError):
    """The required C23 dynamic library could not be loaded."""


class AbiMismatchError(RuntimeError):
    """The native library has an incompatible FFI version or feature set."""


class EqudifError(RuntimeError):
    """A validated C23 mathematical contract failed."""

    def __init__(self, status: int, detail: str):
        self.status = status
        self.detail = detail
        super().__init__(f"vMAR.EQUDIF status {status}: {detail}")


class _FormalV1(C.Structure):
    _fields_ = [
        ("struct_size", C.c_uint32),
        ("contract_version", C.c_uint32),
        ("family", C.c_uint32),
        ("flags", C.c_uint32),
        ("x0", C.c_double),
        ("y0", C.c_double),
        ("dy0", C.c_double),
        ("x1", C.c_double),
        ("equation", C.c_char_p),
        ("conditions", C.c_char_p),
        ("a", C.c_char_p),
        ("b", C.c_char_p),
        ("c", C.c_char_p),
        ("g", C.c_char_p),
        ("reference", C.c_char_p),
    ]


def _find_path(user_path: str | os.PathLike[str] | None) -> str:
    name = {"darwin": "libvmar_equdif.dylib", "win32": "vmar_equdif.dll"}.get(
        sys.platform, "libvmar_equdif.so"
    )
    explicit = user_path if user_path is not None else os.getenv("VMAR_EQUDIF_LIBRARY_PATH")
    if explicit:
        p = Path(explicit).expanduser().resolve(strict=False)
        if not p.is_file() or p.suffix not in (".dylib", ".so", ".dll"):
            raise LibraryNotFoundError(f"native library file not found: {p}")
        return str(p)
    repo = Path(__file__).resolve().parents[3]
    candidates = [
        repo / "build" / name,
        repo / "build-vmar-equdif" / name,
        Path.cwd() / "build" / name,
        Path.cwd() / "build-vmar-equdif" / name,
    ]
    for item in candidates:
        if item.is_file():
            return str(item.resolve())
    found = find_library("vmar_equdif")
    if found:
        return found
    raise LibraryNotFoundError(
        f"{name} not found; run 'make shared' or set VMAR_EQUDIF_LIBRARY_PATH"
    )


def _bind(lib: C.CDLL) -> None:
    def signature(name: str, result: object, *args: object) -> None:
        fn = getattr(lib, f"vmar_equdif_ffi_{name}")
        fn.restype = result
        fn.argtypes = list(args)

    U32, U64, I32, D, V = (C.c_uint32, C.c_uint64, C.c_int32, C.c_double, C.c_void_p)
    P = C.POINTER
    B = C.c_char_p
    signature("abi_version", U32)
    signature("kernel_api_version", U32)
    signature("features", U32)
    signature("pointer_width", U32)
    signature("status_message", B, I32)
    signature("problem_euler", I32, B, D, D, D, P(V))
    signature("problem_order_n", I32, B, B, D, P(V))
    signature("problem_editable", I32, B, B, B, B, D, D, D, D, B, P(V))
    DP = P(D)
    signature("problem_state_space", I32, U32, U32, U32, DP, DP, DP, DP,
              D, DP, D, P(V))
    signature("state_space_field", I32, V, D, DP, DP, DP, U32)
    signature("state_space_output", I32, V, D, DP, DP, DP, U32)
    signature("problem_from_formal_v1", I32, P(_FormalV1), P(V))
    signature("problem_info", I32, V, P(U32), P(D), P(D))
    signature("problem_copy_initial", I32, V, P(D), U32)
    signature("problem_release", I32, P(V))
    signature("integrate", I32, V, I32, U64, P(V))
    signature("trajectory_info", I32, V, P(U32), P(U64), P(U64), P(U64))
    signature("trajectory_copy_state", I32, V, U64, P(D), P(D), U32)
    signature("trajectory_release", I32, P(V))


class NativeLibrary:
    """Load and check a C23 shared library before exposing its functions."""

    def __init__(self, library_path: str | os.PathLike[str] | None = None):
        self.path = _find_path(library_path)
        try:
            self._dll = C.CDLL(self.path)
            _bind(self._dll)
        except (OSError, AttributeError) as exc:
            raise LibraryNotFoundError(f"cannot load vMAR.EQUDIF: {exc}") from exc
        v = int(self._dll.vmar_equdif_ffi_abi_version())
        self.abi_version = (v >> 16, v & 0xFFFF)
        self.kernel_api_version = int(self._dll.vmar_equdif_ffi_kernel_api_version())
        self.features = int(self._dll.vmar_equdif_ffi_features())
        self.pointer_width = int(self._dll.vmar_equdif_ffi_pointer_width())
        if self.abi_version[0] != ABI_MAJOR:
            raise AbiMismatchError(f"requires ABI major {ABI_MAJOR}, got {self.abi_version}")
        if self.abi_version[1] < ABI_MINOR or (self.features & REQUIRED_FEATURES) != REQUIRED_FEATURES:
            raise AbiMismatchError("native ABI minor/features are insufficient")
        if self.pointer_width != C.sizeof(C.c_void_p) * 8:
            raise AbiMismatchError("pointer width mismatch")

    def _check(self, status: int) -> None:
        if status:
            msg = self._dll.vmar_equdif_ffi_status_message(int(status))
            raise EqudifError(int(status), msg.decode("utf-8") if msg else "unknown_error")


def _bytes(value: str | None) -> bytes | None:
    if value is None:
        return None
    if not isinstance(value, str):
        raise TypeError("expressions and conditions must be strings")
    if "\x00" in value:
        raise ValueError("embedded NUL is forbidden")
    return value.encode("utf-8")
