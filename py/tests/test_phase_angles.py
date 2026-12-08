import unittest
from unittest.mock import patch

from emon import EMonDevice
from emon.constants import Mode


class PhaseAngleTest(unittest.TestCase):
    def test_phase_angles_preserve_sign_and_fraction(self):
        # Phase-A capture vectors replayed at the three current-block offsets.
        # Each vector starts with the word preceding the angle field.
        payload = bytearray(4536)
        payload[430:436] = bytes.fromhex("21 00 ff ff 5c ff")
        payload[1398:1404] = bytes.fromhex("19 00 00 00 17 07")
        payload[2366:2372] = bytes.fromhex("08 00 3b 00 ea 61")
        emon = EMonDevice("unused")

        with patch.object(emon, "_call", return_value=bytes(payload)) as call:
            result = emon.get_analog_inputs()

        call.assert_called_once_with(Mode.CALC_ALL)
        self.assertEqual(result.phi_ia_ua, -164 / 65536)
        self.assertEqual(result.phi_ib_ub, 1815 / 65536)
        self.assertEqual(result.phi_ic_uc, 59 + 25066 / 65536)
