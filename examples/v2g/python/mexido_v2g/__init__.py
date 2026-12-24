"""EXI codec for ISO 15118-20. Messages are JSON text with the element names of the XSD.

>>> import mexido_v2g
>>> exi = mexido_v2g.encode('{"supportedAppProtocolRes":{"ResponseCode":"OK_SuccessfulNegotiation","SchemaID":1}}',
...                     "urn:iso:15118:2:2010:AppProtocol")
>>> exi.hex()
'80400040'

Codec has the interface that JosEV's iso15118 expects of an EXI codec, so it can replace the
Java one there:

    EXI().set_exi_codec(mexido_v2g.Codec())
"""

from __future__ import annotations

import ctypes
from pathlib import Path

__version__ = "0.6.0"
__all__ = ["Codec", "EXIError", "decode", "encode"]


class EXIError(ValueError):
    """The message is not valid, or uses something that is not supported."""


_lib = ctypes.CDLL(str(Path(__file__).with_name("libmexido_v2g_python.so")))
_out = [ctypes.POINTER(ctypes.c_void_p), ctypes.POINTER(ctypes.c_size_t)]
_lib.mexido_encode.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_size_t, *_out]
_lib.mexido_decode.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_size_t, ctypes.c_int, *_out]
_lib.mexido_free.argtypes = [ctypes.c_void_p]
_lib.mexido_free.restype = None


def _call(function, *args) -> bytes:
    data, size = ctypes.c_void_p(), ctypes.c_size_t()
    failed = function(*args, ctypes.byref(data), ctypes.byref(size))
    if not data:
        raise MemoryError("mexido ran out of memory")
    try:
        result = ctypes.string_at(data, size.value)
    finally:
        _lib.mexido_free(data)
    if failed:
        raise EXIError(result.decode("utf-8", "replace"))
    return result


def encode(message: str, namespace: str) -> bytes:
    """Encodes a message, or an element that a signature refers to (see decode)."""
    text = message.encode("utf-8")
    return _call(_lib.mexido_encode, namespace.encode("utf-8"), text, len(text))


def decode(stream: bytes, namespace: str, fragment: bool | None = None) -> str:
    """Decodes a message. A fragment is an element that was encoded on its own for a signature,
    such as SignedInfo; the XML signature namespace has nothing else."""
    if fragment is None:
        fragment = namespace == "http://www.w3.org/2000/09/xmldsig#"
    stream = bytes(stream)
    return _call(_lib.mexido_decode, namespace.encode("utf-8"), stream, len(stream), int(fragment)).decode("utf-8")


class Codec:
    """The IEXICodec interface of JosEV's iso15118."""

    def encode(self, message: str, namespace: str) -> bytes:
        return encode(message, namespace)

    def decode(self, stream: bytes, namespace: str) -> str:
        return decode(stream, namespace)

    def get_version(self) -> str:
        return f"mexido {__version__}"
