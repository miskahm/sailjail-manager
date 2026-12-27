"""Check the installed system bus contract without invoking any setters."""
import sys
import xml.etree.ElementTree as ET

expected = {
    "GetApplications": ("", "as"),
    "GetAppInfo": ("s", "a{sv}"),
    "GetGrantedPermissions": ("us", "as"),
    "GetLaunchAllowed": ("us", "i"),
    "SetGrantedPermissions": ("usas", ""),
}

xml = sys.stdin.buffer.read()
if not xml:
    sys.exit("No introspection response received")
interface = ET.fromstring(xml).find("interface[@name='org.sailfishos.sailjaild1']")
if interface is None:
    sys.exit("Missing sailjaild1 interface")
for name, signature in expected.items():
    method = interface.find(f"method[@name='{name}']")
    if method is None:
        sys.exit(f"Missing {name}")
    actual = tuple(
        "".join(arg.attrib["type"] for arg in method.findall("arg")
                if arg.get("direction", "in") == direction)
        for direction in ("in", "out")
    )
    if actual != signature:
        sys.exit(f"{name} expected {signature}, got {actual}")
print("SailJail method signatures verified")
