# dspic33ak-secure-debug v1.0.0


### Release Highlights

- Initial release of Secure Debug feature for dsPIC33AK devices
- Implementation of ECDSA P-384 based authentication mechanism
- Controlled debug access for authorized service personnel
- Protection of device firmware and intellectual property

### Features Added

#### Core Security Features
- Protects device firmware and intellectual property
- Blocks unauthorized external debug or test mode (TMOD) access
- Allows controlled access for trusted service teams
- External debug tools must authenticate successfully before gaining access
- Prevents unauthorized firmware modification in production devices
- Restricts debugging, programming, and erasing operations on secured devices


#### Key Generation & Management
- Automated ECDSA P-384 key pair generation during pre-build stage
- Public key storage in designated Flash memory location (example: 0x80D000)
- Private key secure storage by user

#### Authentication & Debug Access
- 260-byte random challenge generation on device
- ECDSA P-384 signature-based authentication flow
- Signature verification on device before access granted
- External access enabled only after successful authentication







