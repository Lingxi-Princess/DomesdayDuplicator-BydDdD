/************************************************************************

    audio_sync_dialog.cpp

    Choosing the sound-card recorder and input that follow RF capture
    Domesday Duplicator - LaserDisc RF sampler
    SPDX-FileCopyrightText: 2026 BydDdD contributors
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/

#include "audio_sync_dialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include "audio_tool.h"

namespace ddd::gui {

AudioSyncDialog::AudioSyncDialog(const AudioSyncSettings& settings,
                                 QWidget* parent)
    : QDialog(parent), settings_(settings), probe_(this) {
  setWindowTitle(tr("Synchronized audio"));
  setModal(true);
  resize(640, 500);

  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(18, 18, 18, 18);
  layout->setSpacing(12);

  auto* introduction = new QLabel(
      tr("Record the sound card alongside the RF capture. This is audio only: "
         "no video device is opened. The recorder follows the RF capture — it "
         "is started first and stopped once the RF file has closed."),
      this);
  introduction->setWordWrap(true);
  layout->addWidget(introduction);

  enabled_ = new QCheckBox(
      tr("Capture sound-card audio together with each RF capture"), this);
  enabled_->setObjectName(QLatin1String(kEnabledCheckName));
  layout->addWidget(enabled_);

  group_ = new QGroupBox(tr("Sound-card input and recording"), this);
  auto* form = new QFormLayout(group_);
  form->setLabelAlignment(Qt::AlignLeft);
  form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

  backend_ = new QComboBox(group_);
  backend_->setObjectName(QLatin1String(kBackendComboName));
  backend_->addItem(tr("FFmpeg — DirectShow"),
                    static_cast<int>(capture::AudioCaptureBackend::kFfmpeg));
  backend_->addItem(tr("fmedia — WASAPI"),
                    static_cast<int>(capture::AudioCaptureBackend::kFmedia));
  backend_->setToolTip(
      tr("FFmpeg uses the DirectShow sound-card inputs Windows exposes to "
         "capture software. fmedia uses WASAPI and is lighter; both write the "
         "same audio file formats and are stopped cleanly with the RF "
         "capture."));
  form->addRow(tr("Recorder"), backend_);

  tool_label_ = new QLabel(group_);
  tool_label_->setObjectName(QLatin1String(kToolLabelName));
  tool_label_->setWordWrap(true);
  tool_label_->setTextInteractionFlags(Qt::TextSelectableByMouse);
  form->addRow(tr("Program"), tool_label_);

  auto* device_row = new QWidget(group_);
  auto* device_layout = new QHBoxLayout(device_row);
  device_layout->setContentsMargins(0, 0, 0, 0);
  device_ = new QComboBox(device_row);
  device_->setObjectName(QLatin1String(kDeviceComboName));
  device_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
  device_->setMinimumContentsLength(24);
  device_layout->addWidget(device_, 1);
  refresh_ = new QPushButton(tr("Refresh"), device_row);
  refresh_->setObjectName(QLatin1String(kRefreshButtonName));
  refresh_->setToolTip(
      tr("Ask the selected recorder for the sound-card inputs it can see"));
  device_layout->addWidget(refresh_);
  form->addRow(tr("Input device"), device_row);

  hint_label_ = new QLabel(group_);
  hint_label_->setObjectName(QLatin1String(kHintLabelName));
  hint_label_->setWordWrap(true);
  form->addRow(QString(), hint_label_);

  format_ = new QComboBox(group_);
  format_->setObjectName(QLatin1String(kFormatComboName));
  format_->addItem(tr("FLAC — lossless (recommended)"), 
                   static_cast<int>(capture::AudioCaptureFormat::kFlac));
  format_->addItem(tr("WAV — uncompressed PCM"),
                   static_cast<int>(capture::AudioCaptureFormat::kWav));
  format_->addItem(tr("MP3 — compressed"),
                   static_cast<int>(capture::AudioCaptureFormat::kMp3));
  format_->addItem(tr("M4A — AAC, 192 kbit/s"),
                   static_cast<int>(capture::AudioCaptureFormat::kM4a));
  form->addRow(tr("Audio format"), format_);

  sample_rate_ = new QComboBox(group_);
  sample_rate_->setObjectName(QLatin1String(kSampleRateComboName));
  sample_rate_->addItem(tr("Device default"), 0);
  for (const int rate : {44100, 48000, 96000, 192000}) {
    sample_rate_->addItem(tr("%1 Hz").arg(rate), rate);
  }
  sample_rate_->setToolTip(
      tr("Leave this at the device default unless the recording needs a "
         "specific rate. The RF capture rate is always 40 MSPS and is not "
         "changed by this setting."));
  form->addRow(tr("Sample rate"), sample_rate_);

  channels_ = new QComboBox(group_);
  channels_->setObjectName(QLatin1String(kChannelsComboName));
  channels_->addItem(tr("Device default"), 0);
  channels_->addItem(tr("Mono (1 channel)"), 1);
  channels_->addItem(tr("Stereo (2 channels)"), 2);
  form->addRow(tr("Channels"), channels_);
  layout->addWidget(group_);

  auto* timing = new QLabel(
      tr("Timing: RF and sound-card clocks are independent. This is a "
         "synchronized start and stop, not a shared sample clock. The "
         "sidecar (.ddd.yaml) records the audio file and wall-clock anchors: "
         "when the recorder was ready, when RF started, when stop was "
         "requested and when recording finished."),
      this);
  timing->setWordWrap(true);
  layout->addWidget(timing);

  auto* buttons = new QDialogButtonBox(
      QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
  layout->addWidget(buttons);

  connect(enabled_, &QCheckBox::toggled, this, [this](bool) { UpdateControls(); });
  connect(backend_, &QComboBox::currentIndexChanged, this, [this](int) {
    if (loading_) {
      return;
    }
    pending_device_.clear();
    UpdateToolState();
    RefreshDevices();
  });
  connect(refresh_, &QPushButton::clicked, this,
          [this] { RefreshDevices(); });
  connect(&probe_, &AudioDeviceProbe::Finished, this,
          &AudioSyncDialog::OnProbeFinished);
  connect(buttons, &QDialogButtonBox::accepted, this,
          [this] { OnAccept(); });
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

  LoadFromSettings();
}

capture::AudioCaptureBackend AudioSyncDialog::SelectedBackend() const {
  return static_cast<capture::AudioCaptureBackend>(
      backend_->currentData().toInt());
}

capture::AudioCaptureFormat AudioSyncDialog::SelectedFormat() const {
  return static_cast<capture::AudioCaptureFormat>(
      format_->currentData().toInt());
}

QString AudioSyncDialog::SelectedDevice() const {
  if (SelectedBackend() == capture::AudioCaptureBackend::kFfmpeg) {
    const QString typed = device_->currentText().trimmed();
    return typed.isEmpty() ? device_->currentData().toString() : typed;
  }
  QString id = device_->currentData().toString();
  return id.isEmpty() ? QStringLiteral("0") : id;
}

void AudioSyncDialog::LoadFromSettings() {
  loading_ = true;
  enabled_->setChecked(settings_.enabled);
  backend_->setCurrentIndex(
      backend_->findData(static_cast<int>(settings_.backend)));
  format_->setCurrentIndex(format_->findData(static_cast<int>(settings_.format)));
  int rate_index = sample_rate_->findData(settings_.sample_rate_hz);
  sample_rate_->setCurrentIndex(rate_index < 0 ? 0 : rate_index);
  int channel_index = channels_->findData(settings_.channels);
  channels_->setCurrentIndex(channel_index < 0 ? 0 : channel_index);
  pending_device_ = settings_.device;
  loading_ = false;

  UpdateToolState();
  UpdateControls();
  RefreshDevices();
}

void AudioSyncDialog::UpdateToolState() {
  tool_path_ = FindAudioTool(SelectedBackend());
  if (tool_path_.isEmpty()) {
    tool_label_->setText(
        tr("Not found. Keep the bundled ffmpeg or fmedia folder beside "
           "BydDdD.exe, or put the program on PATH."));
  } else {
    // A full absolute path is too long to wrap inside this form row (Qt cannot
    // break an unbroken Windows path cleanly). Show the executable name and
    // keep the full path in the tooltip.
    tool_label_->setText(QFileInfo(tool_path_).fileName());
    tool_label_->setToolTip(QDir::toNativeSeparators(tool_path_));
  }
  if (tool_path_.isEmpty()) {
    tool_label_->setToolTip(tool_label_->text());
  }
}

void AudioSyncDialog::UpdateControls() {
  group_->setEnabled(enabled_->isChecked());
  if (enabled_->isChecked() && tool_path_.isEmpty()) {
    hint_label_->setText(tr("This recorder is not available."));
  } else if (enabled_->isChecked() && !probe_started_ &&
             device_->count() == 0) {
    hint_label_->setText(tr("No input devices have been listed yet."));
  }
}

void AudioSyncDialog::RefreshDevices() {
  probe_started_ = false;
  if (tool_path_.isEmpty()) {
    const QSignalBlocker blocker(device_);
    device_->clear();
    device_->setEditable(false);
    hint_label_->setText(tr("The audio recorder was not found."));
    refresh_->setEnabled(false);
    return;
  }

  refresh_->setEnabled(false);
  hint_label_->setText(tr("Looking for sound-card inputs…"));

  // Show the saved choice straight away while the probe is in flight. For
  // FFmpeg the device id is the display text and the combo is editable; for
  // fmedia a numeric id is enough until its human-readable name arrives.
  if (!pending_device_.isEmpty() && device_->count() == 0) {
    if (SelectedBackend() == capture::AudioCaptureBackend::kFfmpeg) {
      device_->setEditable(true);
      device_->setEditText(pending_device_);
    } else {
      device_->setEditable(false);
      device_->addItem(tr("capture #%1").arg(pending_device_),
                       pending_device_);
    }
  }

  probe_started_ = true;
  probe_.Start(SelectedBackend(), tool_path_);
}

void AudioSyncDialog::OnProbeFinished(
    capture::AudioCaptureBackend backend,
    const std::vector<ddd::capture::AudioDevice>& devices,
    const QString& error) {
  if (backend != SelectedBackend()) {
    return;
  }
  probe_started_ = false;
  refresh_->setEnabled(true);

  const QSignalBlocker blocker(device_);
  const QString wanted =
      device_->count() > 0 && device_->currentData().isValid()
          ? device_->currentData().toString()
          : pending_device_;
  device_->clear();

  if (backend == capture::AudioCaptureBackend::kFfmpeg) {
    device_->setEditable(true);
    for (const capture::AudioDevice& device : devices) {
      device_->addItem(QString::fromStdString(device.name),
                       QString::fromStdString(device.id));
    }
    const int match = device_->findData(wanted);
    if (match >= 0) {
      device_->setCurrentIndex(match);
    } else if (!wanted.isEmpty()) {
      device_->setEditText(wanted);
    } else if (device_->count() > 0) {
      device_->setCurrentIndex(0);
    }
  } else {
    device_->setEditable(false);
    device_->addItem(tr("System default capture device"), QStringLiteral("0"));
    for (const capture::AudioDevice& device : devices) {
      QString label = tr("#%1 · %2")
                          .arg(QString::fromStdString(device.id),
                               QString::fromStdString(device.name));
      if (device.is_default) {
        label += QStringLiteral(" ") + tr("(system default)");
      }
      if (device.default_channels > 0 && device.default_sample_rate_hz > 0) {
        label += tr(" — %1 ch, %2 Hz")
                     .arg(device.default_channels)
                     .arg(device.default_sample_rate_hz);
      }
      device_->addItem(label, QString::fromStdString(device.id));
    }
    const int match = device_->findData(wanted.isEmpty() ? QStringLiteral("0")
                                                        : wanted);
    device_->setCurrentIndex(match >= 0 ? match : 0);
  }
  pending_device_.clear();

  if (!error.isEmpty()) {
    hint_label_->setText(error);
  } else if (devices.empty() &&
             backend == capture::AudioCaptureBackend::kFfmpeg) {
    hint_label_->setText(
        tr("No DirectShow audio capture inputs were reported. Check that a "
           "sound-card input is enabled and its driver is installed. You may "
           "also type a device name if you know it."));
  } else if (devices.empty()) {
    hint_label_->setText(
        tr("No named capture inputs were reported; the system default is "
           "still available."));
  } else if (backend == capture::AudioCaptureBackend::kFfmpeg) {
    hint_label_->setText(tr("FFmpeg will open this input as an audio-only "
                            "DirectShow device."));
  } else {
    hint_label_->setText(tr("fmedia will open this input through WASAPI."));
  }
  UpdateControls();
}

AudioSyncSettings AudioSyncDialog::Settings() const {
  AudioSyncSettings result = settings_;
  result.enabled = enabled_->isChecked();
  result.backend = SelectedBackend();
  result.format = SelectedFormat();
  result.device = SelectedDevice();
  result.sample_rate_hz = sample_rate_->currentData().toInt();
  result.channels = channels_->currentData().toInt();
  return result;
}

void AudioSyncDialog::OnAccept() {
  if (enabled_->isChecked()) {
    if (tool_path_.isEmpty()) {
      QMessageBox::warning(
          this, tr("Audio recorder not found"),
          tr("Restore the bundled ffmpeg or fmedia folder beside the "
             "application, or choose a recorder that is available."));
      return;
    }
    if (SelectedDevice().isEmpty()) {
      QMessageBox::warning(
          this, tr("No input device chosen"),
          tr("Choose a sound-card input. Select Refresh to list the inputs "
             "the recorder can see, or type a DirectShow device name."));
      return;
    }
  }
  accept();
}

}  // namespace ddd::gui
