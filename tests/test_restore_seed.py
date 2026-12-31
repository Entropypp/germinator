import unittest
from unittest.mock import patch

from core.app_state import seed_store
from screens.tools.restore_seed import RestoreSeed
from screens.tools.word_picker import WordPicker


MNEMONICS = (
    ["abandon"] * 11 + ["about"],
    ["abandon"] * 23 + ["art"],
)


class RestoreSeedTests(unittest.TestCase):

    def setUp(self):
        seed_store.clear()

    def test_checksum_picker_is_the_final_word_for_both_lengths(self):
        for words in MNEMONICS:
            count = len(words)
            picker = WordPicker(
                None,
                None,
                word_number=count,
                word_total=count,
                previous_words=words[:-1],
            )

            self.assertTrue(picker.is_final_word)
            self.assertIn(words[-1], picker.valid_words)
            self.assertIn(words[-1], picker.matches)

            prior_picker = WordPicker(
                None,
                None,
                word_number=count - 1,
                word_total=count,
                previous_words=words[:-2],
            )
            self.assertFalse(prior_picker.is_final_word)

    def test_restore_saves_valid_12_and_24_word_mnemonics(self):
        for words in MNEMONICS:
            restore = RestoreSeed(None, None, word_count=len(words))
            restore.words = words[:]

            with patch(
                "screens.tools.restore_seed.validate_mnemonic",
                return_value=True,
            ), patch(
                "screens.tools.restore_seed.master_fingerprint",
                return_value="73C5DA0A",
            ):
                restore.seed_complete()

            self.assertTrue(restore.completed)
            self.assertTrue(restore.checksum_valid)
            self.assertIsNone(restore.save_error)
            saved = seed_store.get(restore.seed_id)
            self.assertEqual(saved["words"], tuple(words))

    def test_invalid_checksum_does_not_attempt_fingerprint_or_save(self):
        restore = RestoreSeed(None, None, word_count=12)
        restore.words = MNEMONICS[0][:-1] + ["zoo"]

        with patch(
            "screens.tools.restore_seed.validate_mnemonic",
            return_value=False,
        ), patch(
            "screens.tools.restore_seed.master_fingerprint",
        ) as fingerprint:
            restore.seed_complete()

        self.assertTrue(restore.completed)
        self.assertFalse(restore.checksum_valid)
        self.assertEqual(restore.save_error, "INVALID CHECKSUM")
        self.assertEqual(seed_store.count(), 0)
        fingerprint.assert_not_called()


if __name__ == "__main__":
    unittest.main()
