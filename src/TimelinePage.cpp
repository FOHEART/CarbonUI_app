/**
 * @file  TimelinePage.cpp
 * @brief 时间轴测试页实现：装配 / 文件导入 / 外部帧显示 / 双语覆写（接口见 TimelinePage.h）。
 * @author FOHEART
 * @date  2026-12-14
 * @version 1.0.0
 *
 * @details
 * 时间轴控件自身的按钮与数码管外观全部由 CarbonUITimeline 负责；本页只用
 * CarbonUIQPushButton 刷两个入口按钮，并把时间轴的 frameChanged() 接到独立的
 * QLabel，演示"控件只管帧号、帧内容由外部控件显示"的分工。
 *
 * 本源码基于 Mozilla Public License 2.0 发布：
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <array>

#include "TimelinePage.h"

#include "CarbonUIQComboBox.h"
#include "CarbonUITimeline.h"
#include "CarbonUIQPushButton.h"

#include <QtCore/QFile>
#include <QtCore/QRegularExpression>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QVBoxLayout>

namespace {
/// objectName 常量：供界面测试与查找使用。
const char* const kNameHint = "labelTimelineHint";
const char* const kNameGroupFrame = "groupBoxFrameView";
const char* const kNameFrameView = "labelFrameView";
const char* const kNameOpenFile = "buttonOpenTimelineFile";
const char* const kNameDemo = "buttonLoadDemoTimeline";
const char* const kNameDemoFrames = "comboDemoTimelineFrames";

/// 示例帧数候选与默认帧率；120 帧为默认项，与既有测试保持一致。
const std::array<int, 6> kDemoFrameChoices{50, 100, 120, 250, 500, 1000};
constexpr int kDefaultDemoFrames = 120;
constexpr int kDemoFps = 30;
/// 文件解析失败时的兜底参数。
constexpr int kFallbackFrames = 120;
constexpr int kFallbackFps = 30;
/// 解析上限：避免异常文件把滚动条范围撑爆。
constexpr int kMaxFrames = 1000000;
constexpr int kMaxFps = 240;

/**
 * @brief 从文本中提取 "key ... 数字" 形式的值。
 * @param[in] text     文件全文。
 * @param[in] key      键名（按单词边界匹配）。
 * @param[in] fallback 未匹配或解析失败时的返回值。
 * @return 解析出的整数或 @p fallback。
 */
int extractIntValue(const QString& text, const QString& key, int fallback) {
	// 键名后可跟可选的引号（兼容 JSON）与冒号/等号（兼容 key=value 文本）。
	const QRegularExpression pattern(QStringLiteral("\\b%1\\b[\"']?\\s*[:=]?\\s*(\\d+)").arg(key));
	const QRegularExpressionMatch match = pattern.match(text);
	if (!match.hasMatch()) {
		return fallback;
	}
	bool ok = false;
	const int value = match.captured(1).toInt(&ok);
	return ok ? value : fallback;
}
} // namespace

/**
 * @brief 构造时间轴页：装配 -> 风格 -> 信号（详见 TimelinePage.h）。
 * @param[in] parent 父控件指针，可为 NULL；通常由主窗口持有。
 */
TimelinePage::TimelinePage(QWidget* parent) : GalleryPage(parent) {
	buildUi();
	applyStyles();
	connectPageSignals();
}

/**
 * @brief 构建控件树与布局：说明文字 + 时间轴 + 外部帧内容 + 文件入口。
 */
void TimelinePage::buildUi() {
	auto* pageLayout = new QVBoxLayout(this);
	pageLayout->setContentsMargins(8, 8, 8, 8);
	pageLayout->setSpacing(6);

	labelHint_ = new QLabel(this);
	labelHint_->setObjectName(QLatin1String(kNameHint));
	labelHint_->setWordWrap(true);
	pageLayout->addWidget(labelHint_);

	timeline_ = new CarbonUITimeline(this);
	pageLayout->addWidget(timeline_);

	// 外部帧内容：时间轴只发帧号，真正的帧画面/内容由本标签渲染。
	groupBoxFrame_ = new QGroupBox(this);
	groupBoxFrame_->setObjectName(QLatin1String(kNameGroupFrame));
	auto* frameLayout = new QVBoxLayout(groupBoxFrame_);
	frameView_ = new QLabel(groupBoxFrame_);
	frameView_->setObjectName(QLatin1String(kNameFrameView));
	frameView_->setAlignment(Qt::AlignCenter);
	frameView_->setWordWrap(true);
	frameView_->setMinimumHeight(100);
	frameLayout->addWidget(frameView_);
	pageLayout->addWidget(groupBoxFrame_, 1);

	auto* buttonRow = new QHBoxLayout;
	buttonRow->setSpacing(8);
	buttonOpenFile_ = new QPushButton(this);
	buttonOpenFile_->setObjectName(QLatin1String(kNameOpenFile));
	buttonDemo_ = new QPushButton(this);
	buttonDemo_->setObjectName(QLatin1String(kNameDemo));
	buttonRow->addWidget(buttonOpenFile_);
	comboDemoFrames_ = new CarbonUIQComboBox(this);
	comboDemoFrames_->setObjectName(QLatin1String(kNameDemoFrames));
	for (int frames : kDemoFrameChoices) {
		comboDemoFrames_->addItem(QString::number(frames) + langText(" 帧", " frames"), frames);
	}
	comboDemoFrames_->setCurrentIndex(comboDemoFrames_->findData(kDefaultDemoFrames));
	buttonRow->addWidget(comboDemoFrames_);
	buttonRow->addWidget(buttonDemo_);
	buttonRow->addStretch(1);
	pageLayout->addLayout(buttonRow);
}

/**
 * @brief 应用 CarbonUI 按钮风格：两个入口按钮与时间轴按钮保持同一外观。
 */
void TimelinePage::applyStyles() {
	CarbonUIQPushButton::applyStyle(buttonOpenFile_, CarbonUIQPushButton::Shape_RoundAll);
	CarbonUIQPushButton::applyStyle(buttonDemo_, CarbonUIQPushButton::Shape_RoundAll);
}

/**
 * @brief 连接时间轴状态/录制/帧号事件与两个文件入口（文案按当前语言取值）。
 */
void TimelinePage::connectPageSignals() {
	connect(timeline_, &CarbonUITimeline::stateChanged, this,
	        [this](CarbonUITimeline::State state) {
		        switch (state) {
		        case CarbonUITimeline::State::Recording:
			        emit statusMessage(langText("时间轴：进入录制状态", "Timeline: recording"));
			        break;
		        case CarbonUITimeline::State::Recorded:
			        emit statusMessage(
			            langText("时间轴：录制结束状态", "Timeline: recording finished"));
			        break;
		        case CarbonUITimeline::State::Playing:
			        emit statusMessage(langText("时间轴：进入播放状态", "Timeline: playback"));
			        break;
		        }
	        });
	connect(timeline_, &CarbonUITimeline::recordingStarted, this, [this](int fps) {
		emit statusMessage(langText("开始录制：", "Recording started at ") + QString::number(fps) +
		                   QStringLiteral(" fps"));
	});
	connect(timeline_, &CarbonUITimeline::recordingStopped, this,
	        [this](qint64 elapsedMs, int frames) {
		        emit statusMessage(langText("录制结束：", "Recording finished: ") +
				                   QString::number(frames) + langText(" 帧 / ", " frames / ") +
				                   QString::number(elapsedMs) + QStringLiteral(" ms"));
	        });
	connect(timeline_, &CarbonUITimeline::frameChanged, this, [this](int) { refreshFrameView(); });
	connect(timeline_, &CarbonUITimeline::playbackFinished, this, [this] {
		emit statusMessage(langText("播放到最后一帧", "Playback reached the last frame"));
	});

	connect(buttonOpenFile_, &QPushButton::clicked, this, &TimelinePage::openPlaybackFile);
	connect(buttonDemo_, &QPushButton::clicked, this, &TimelinePage::loadDemoPlayback);
	// 切换示例帧数时同步按钮文案，点击后才真正载入。
	connect(comboDemoFrames_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
	        [this](int) { updateDemoButtonText(); });
}

/**
 * @brief 打开外部文件并导入总帧数/帧率（详见 TimelinePage.h）。
 */
void TimelinePage::openPlaybackFile() {
	const QString path = QFileDialog::getOpenFileName(
	    this, langText("打开时间轴文件", "Open timeline file"), QString(),
	    langText("文本文件 (*.txt *.json);;所有文件 (*)",
		         "Text files (*.txt *.json);;All files (*)"));
	if (path.isEmpty()) {
		return;
	}

	QFile file(path);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
		emit statusMessage(langText("无法打开文件：", "Failed to open file: ") + path);
		return;
	}
	const QString content = QString::fromUtf8(file.readAll());

	int totalFrames = extractIntValue(content, QStringLiteral("totalFrames"), -1);
	if (totalFrames < 0) {
		totalFrames = extractIntValue(content, QStringLiteral("total_frames"), kFallbackFrames);
	}
	int fps = extractIntValue(content, QStringLiteral("fps"), -1);
	if (fps < 0) {
		fps = extractIntValue(content, QStringLiteral("frameRate"), -1);
	}
	if (fps < 0) {
		fps = extractIntValue(content, QStringLiteral("frame_rate"), kFallbackFps);
	}
	totalFrames = qBound(1, totalFrames, kMaxFrames);
	fps = qBound(1, fps, kMaxFps);

	timeline_->loadPlayback(totalFrames, static_cast<double>(fps), path);
	emit statusMessage(langText("已打开：", "Opened: ") + QString::number(totalFrames) +
	                   langText(" 帧 / ", " frames / ") + QString::number(fps) +
	                   QStringLiteral(" fps"));
}

/**
 * @brief 载入内置示例数据（详见 TimelinePage.h）。
 */
int TimelinePage::loadDemoPlayback() {
	const int frames =
	    comboDemoFrames_ == nullptr ? kDefaultDemoFrames : comboDemoFrames_->currentData().toInt();
	timeline_->loadPlayback(frames, static_cast<double>(kDemoFps), QStringLiteral("demo"));
	emit statusMessage(langText("已载入示例：", "Demo loaded: ") + QString::number(frames) +
	                   langText(" 帧 / ", " frames / ") + QString::number(kDemoFps) +
	                   QStringLiteral(" fps"));
	return frames;
}

/**
 * @brief 让「载入示例」按钮文案跟随示例帧数下拉框。
 */
void TimelinePage::updateDemoButtonText() {
	const int frames =
	    comboDemoFrames_ == nullptr ? kDefaultDemoFrames : comboDemoFrames_->currentData().toInt();
	buttonDemo_->setText(langText("载入示例（%1 帧 / %2 fps）", "Load demo (%1 frames / %2 fps)")
	                         .arg(frames)
	                         .arg(kDemoFps));
}

/**
 * @brief 按时间轴当前帧号刷新外部帧内容标签（详见 TimelinePage.h）。
 * @details 背景色随帧号在色环上移动，肉眼即可确认"帧号由时间轴管理、帧内容
 *          由外部控件渲染"的分工。
 */
void TimelinePage::refreshFrameView() {
	if (timeline_ == nullptr || frameView_ == nullptr) {
		return;
	}
	const int total = timeline_->totalFrames();
	const int frame = timeline_->currentFrame();
	if (total <= 0 || frame <= 0) {
		frameView_->setStyleSheet(QStringLiteral(
		    "QLabel { background-color: #1e1e1e; color: #676767; border: 1px dashed #676767;"
		    " border-radius: 6px; }"));
		frameView_->setText(langText("尚未载入文件\n帧内容由外部控件显示",
		                             "No file loaded\nframe content is "
		                             "rendered by an external widget"));
		return;
	}

	const int hue = (frame * 359) / total;
	frameView_->setStyleSheet(
	    QStringLiteral("QLabel { background-color: hsl(%1, 140, 60); color: #ffffff;"
		               " border: 1px solid #676767; border-radius: 6px; font-size: 14px; }")
	        .arg(hue));
	frameView_->setText(langText("帧内容（外部控件）\n当前帧：", "Frame content (external widget)\n"
	                                                             "current frame: ") +
	                    QString::number(frame) + QStringLiteral(" / ") + QString::number(total));
}

/**
 * @brief 按当前语言覆写页内全部文本并下发时间轴按钮文案（详见 TimelinePage.h）。
 */
void TimelinePage::retranslatePage() {
	labelHint_->setText(langText(
	    "时间轴控件：录制 / 录制结束 / 播放三种互斥状态。录制时右侧数码管显示时长"
	    "（时:分:秒.毫秒）与总帧数；打开文件后进入播放态，可拖动水平滚动条定位帧号，"
	    "帧内容由下方外部控件显示。",
	    "Timeline widget with three mutually exclusive states: recording, recorded and "
	    "playback. While recording the LCDs show elapsed time (h:m:s.ms) and total frames. "
	    "Opening a file switches to playback: drag the horizontal bar to pick a frame, and the "
	    "frame content is rendered by the external widget below."));
	groupBoxFrame_->setTitle(langText("帧内容（外部控件）", "Frame content (external widget)"));
	buttonOpenFile_->setText(langText("打开文件...", "Open file..."));
	for (int i = 0; i < comboDemoFrames_->count(); ++i) {
		comboDemoFrames_->setItemText(i, QString::number(comboDemoFrames_->itemData(i).toInt()) +
		                                     langText(" 帧", " frames"));
	}
	updateDemoButtonText();

	CarbonUITimelineLabels labels;
	labels.record = langText("录制", "Record");
	labels.stopRecord = langText("停止录制", "Stop");
	labels.play = langText("播放", "Play");
	labels.pause = langText("暂停", "Pause");
	labels.reset = langText("快进到第一帧", "Go to first frame");
	labels.nextFrame = langText("下一帧", "Next frame");
	labels.previousFrame = langText("上一帧", "Previous frame");
	labels.lastFrame = langText("快进到最后一帧", "Go to last frame");
	labels.loop = langText("循环播放", "Loop playback");
	labels.timecode = langText("当前帧时间", "Current frame time");
	labels.frameIndex = langText("当前帧 / 总帧数", "Current / total frames");
	labels.settings = langText("时间轴设置", "Timeline settings");
	labels.timelineSection = langText("时间轴", "Timeline");
	labels.timelineFrames = langText("帧", "Frames");
	labels.timelineTimecode = langText("时间码", "Timecode");
	// 紧凑传输条上的标题只留最短文案，避免挤占滑轨宽度。
	labels.frameRate = langText("帧率", "FPS");
	timeline_->setLabels(labels);

	refreshFrameView();
}
