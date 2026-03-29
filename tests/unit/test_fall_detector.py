import pytest

from tests.reference.control_models import (
    FallDetectorConfig,
    FallDetectorState,
    fall_detector_update,
)


@pytest.mark.unit
def test_fall_requires_threshold_count() -> None:
    cfg = FallDetectorConfig(
        fall_angle_deg=50.0,
        recover_angle_deg=10.0,
        fall_count_threshold=3,
        recover_count_threshold=3,
    )
    state = FallDetectorState()

    assert not fall_detector_update(state, cfg, 60.0)
    assert not fall_detector_update(state, cfg, 60.0)
    assert fall_detector_update(state, cfg, 60.0)


@pytest.mark.unit
def test_recovery_requires_recovery_count() -> None:
    cfg = FallDetectorConfig(
        fall_angle_deg=50.0,
        recover_angle_deg=10.0,
        fall_count_threshold=2,
        recover_count_threshold=2,
    )
    state = FallDetectorState()

    fall_detector_update(state, cfg, 70.0)
    assert fall_detector_update(state, cfg, 70.0)
    assert fall_detector_update(state, cfg, 5.0)
    assert not fall_detector_update(state, cfg, 5.0)


@pytest.mark.unit
def test_mid_band_resets_counters() -> None:
    cfg = FallDetectorConfig(
        fall_angle_deg=50.0,
        recover_angle_deg=10.0,
        fall_count_threshold=4,
        recover_count_threshold=4,
    )
    state = FallDetectorState()

    fall_detector_update(state, cfg, 70.0)
    assert state.fall_counter == 1

    fall_detector_update(state, cfg, 20.0)
    assert state.fall_counter == 0
    assert state.recover_counter == 0
