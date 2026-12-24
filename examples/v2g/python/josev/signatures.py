"""Signs with one codec and verifies with the other, using JosEV's own signature code.

Runs in the "java" image; see run.sh. The digest and the ECDSA signature cover the EXI bytes of
the signed element and of SignedInfo, so verification only succeeds if both codecs agree on
every bit.
"""

import mexido_v2g
from iso15118.shared.exi_codec import EXI
from iso15118.shared.exificient_exi_codec import ExificientEXICodec
from iso15118.shared.messages.enums import Namespace, Protocol
from iso15118.shared.messages.iso15118_20.common_messages import PnCAuthReqParams
from iso15118.shared.messages.xmldsig import Signature
from iso15118.shared.security import (
    CertPath,
    KeyEncoding,
    KeyPasswordPath,
    KeyPath,
    create_signature,
    load_cert_chain,
    load_priv_key,
    verify_signature,
)
from iso15118.shared.settings import load_shared_settings

load_shared_settings()
codecs = {"java": ExificientEXICodec(), "mexido": mexido_v2g.Codec()}
exi = EXI()


def exi_bytes(codec: str, element) -> bytes:
    exi.set_exi_codec(codecs[codec])
    return exi.to_exi(element, Namespace.ISO_V20_COMMON_MSG)


def chain(leaf, sub_ca2, sub_ca1, **more):
    return load_cert_chain(Protocol.ISO_15118_20_DC, leaf, sub_ca2, sub_ca1, **more)


contract = chain(CertPath.CONTRACT_LEAF_DER, CertPath.MO_SUB_CA2_DER, CertPath.MO_SUB_CA1_DER)
signed = {
    "PnC_AReqAuthorizationMode": (
        PnCAuthReqParams(gen_challenge=bytes(range(16)), contract_cert_chain=contract, id="id1"),
        load_priv_key(KeyPath.CONTRACT_LEAF_PEM, KeyEncoding.PEM, KeyPasswordPath.CONTRACT_LEAF_KEY_PASSWORD),
        contract.certificate,
    ),
    "OEMProvisioningCertificateChain": (
        chain(CertPath.OEM_LEAF_DER, CertPath.OEM_SUB_CA2_DER, CertPath.OEM_SUB_CA1_DER, id="id1"),
        load_priv_key(KeyPath.OEM_LEAF_PEM, KeyEncoding.PEM, KeyPasswordPath.OEM_LEAF_KEY_PASSWORD),
        chain(CertPath.OEM_LEAF_DER, CertPath.OEM_SUB_CA2_DER, CertPath.OEM_SUB_CA1_DER).certificate,
    ),
}

for name, (element, key, certificate) in signed.items():
    assert exi_bytes("java", element) == exi_bytes("mexido", element), name
    for signer in codecs:
        signature = create_signature([("id1", exi_bytes(signer, element))], key)
        for verifier in codecs:
            data = exi_bytes(verifier, element)
            assert verify_signature(signature, [("id1", data)], certificate), (name, signer, verifier)

            # Each of the two layers must notice a change.
            assert not verify_signature(signature, [("id1", data[:-1] + b"\x01")], certificate)
            other = Signature.parse_obj(signature.dict(by_alias=True))
            other.signed_info.reference[0].uri = "#id2"
            assert not verify_signature(other, [("id2", data)], certificate)
            print(f"{name}: signed with {signer}, verified with {verifier}")
print("PASS")
