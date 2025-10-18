"""
gptp4l配置文件参数验证模块

该模块提供了验证远程Linux设备上gptp4l配置文件参数的功能。
主要用于基于Pytest的关键字驱动测试框架。

使用示例：
    >>> from gptp4l_config import verify_gptp4l_config_parameter
    >>> verify_gptp4l_config_parameter("priority1", "100")
    >>> verify_gptp4l_config_parameter("logSyncInterval", "-3")
"""

import re
from typing import Any, Optional

CONFIG_PATH = "/etc/gptp4l_master.conf"

try:
    from ssh_utils import ssh_cmd  # type: ignore[attr-defined]
except ImportError:  # pragma: no cover - provided by the test environment
    ssh_cmd = None  # type: ignore[assignment]

__all__ = ["verify_gptp4l_config_parameter"]


def _remove_inline_comments(line: str) -> str:
    """Strip inline comments while respecting quoted strings."""
    in_string = False
    string_char = ""
    i = 0
    while i < len(line):
        ch = line[i]
        if ch in {'"', "'"}:
            if not in_string:
                in_string = True
                string_char = ch
            elif string_char == ch:
                in_string = False
        if not in_string:
            if line.startswith("//", i):
                return line[:i]
            if ch in {"#", ";"} and (i == 0 or line[i - 1].isspace()):
                return line[:i]
        i += 1
    return line


def _normalize_value(raw_value: Any) -> Any:
    if isinstance(raw_value, (bytes, bytearray)):
        raw_value = raw_value.decode("utf-8", errors="ignore")
    if raw_value is None:
        return None
    text = str(raw_value).strip()
    if not text:
        return ""
    text = text.strip('"').strip("'")
    lowered = text.lower()
    if lowered in {"true", "false"}:
        return lowered == "true"
    try:
        return int(text, 0)
    except ValueError:
        pass
    try:
        return float(text)
    except ValueError:
        pass
    return text


def _extract_parameter_value(config_text: str, param_name: str) -> Optional[str]:
    pattern = re.compile(rf"^\s*{re.escape(param_name)}\b", re.IGNORECASE)
    for line in config_text.splitlines():
        stripped = line.strip()
        if not stripped:
            continue
        if stripped.startswith(('#', ';', '//')):
            continue
        if stripped.startswith('[') and stripped.endswith(']'):
            continue
        without_comments = _remove_inline_comments(line)
        candidate = without_comments.strip()
        if not candidate:
            continue
        if not pattern.match(candidate):
            continue
        if '=' in candidate:
            key, value = candidate.split('=', 1)
        else:
            parts = candidate.split(None, 1)
            if len(parts) == 1:
                key = parts[0]
                value = ""
            else:
                key, value = parts
        if key.strip() == param_name:
            return value.strip()
    return None


def verify_gptp4l_config_parameter(param_name: str, expected_value: str):
    """验证gptp4l配置文件中的参数值
    
    Args:
        param_name: 配置参数名称（如 "priority1", "logAnnounceInterval", "logSyncInterval"）
        expected_value: 期望的参数值（如 "100", "0", "-3"）
    
    Raises:
        AssertionError: 当参数不存在、值不匹配或读取失败时
    """
    assert isinstance(param_name, str) and param_name.strip(), "Parameter name must be a non-empty string"
    
    if ssh_cmd is None:
        try:
            from ssh_utils import ssh_cmd as _ssh_cmd_func  # type: ignore[attr-defined,no-redef]
        except ImportError:
            assert False, "ssh_cmd function is not available. Ensure it is defined in the test environment."
    else:
        _ssh_cmd_func = ssh_cmd
    
    assert callable(_ssh_cmd_func), "ssh_cmd must be callable"
    
    try:
        config_content = _ssh_cmd_func(f"cat {CONFIG_PATH}")
    except Exception as exc:
        assert False, f"Failed to read gptp4l configuration: {exc}"
    if isinstance(config_content, (bytes, bytearray)):
        config_content = config_content.decode("utf-8", errors="ignore")
    assert isinstance(config_content, str) and config_content.strip(), "Empty configuration content received from SSH command"
    actual_raw_value = _extract_parameter_value(config_content, param_name.strip())
    assert actual_raw_value is not None, f"Parameter '{param_name}' not found in {CONFIG_PATH}"
    assert actual_raw_value.strip(), f"Parameter '{param_name}' has an empty value in {CONFIG_PATH}"
    actual_value = _normalize_value(actual_raw_value)
    expected_normalized = _normalize_value(expected_value)
    assert actual_value == expected_normalized, (
        f"Parameter '{param_name}' mismatch: expected {expected_value!r} (normalized: {expected_normalized!r}) "
        f"but found {actual_raw_value!r} (normalized: {actual_value!r})"
    )
