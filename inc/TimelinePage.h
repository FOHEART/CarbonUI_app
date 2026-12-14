/**
 * @file  TimelinePage.h
 * @brief 时间轴测试页声明：CarbonUITimeline 三态演示 + 外部帧内容显示控件。
 * @author FOHEART
 * @date  2026-12-14
 * @version 1.0.0
 * @ingroup carbonui_app_core
 *
 * @details
 * 主界面新增的时间轴 Tab 页。页面本身只做三件事：
 *  1. 装配 CarbonUITimeline 控件与一个独立的"外部帧内容"标签，证明时间轴
 *     控件只管理帧号、帧内容由宿主控件渲染；
 *  2. 提供「打开文件...」与「载入示例」两个入口，把文件中的总帧数与帧率交给
 *     时间轴控件，使其进入播放态；示例帧数可从下拉框选择（50 / 100 / 120 /
 *     250 / 500 / 1000 帧），用于检查不同总帧数下的刻度尺效果；
 *  3. 把时间轴的状态 / 录制结果 / 播放结束事件转成状态栏消息，并按当前帧号
 *     刷新外部帧内容标签。
 *
 * 线程安全：仅允许在 GUI 主线程使用。
 */

#ifndef CARBONUI_APP_TIMELINEPAGE_H
#define CARBONUI_APP_TIMELINEPAGE_H

#include "GalleryPage.h"

#include <QtWidgets/QGroupBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>

class CarbonUITimeline;
class QComboBox;

/**
 * @brief 时间轴测试页：CarbonUITimeline 三态交互演示。
 */
class TimelinePage : public GalleryPage {
	Q_OBJECT

  public:
	/**
	 * @brief 构造时间轴页：装配控件、应用 CarbonUI 风格、接入交互反馈。
	 * @param[in] parent 父控件指针，可为 NULL；通常由主窗口持有。
	 */
	explicit TimelinePage(QWidget* parent = nullptr);

  protected:
	/**
	 * @brief 按当前语言覆写页内全部文本（详见 GalleryPage::retranslatePage）。
	 */
	void retranslatePage() override;

  private:
	void buildUi();            ///< 构建控件树与布局（仅构造时调用）。
	void applyStyles();        ///< 应用 CarbonUI 按钮风格（仅构造时调用）。
	void connectPageSignals(); ///< 连接时间轴与按钮信号（仅构造时调用）。

	/**
	 * @brief 打开外部文件：解析总帧数与帧率后让时间轴进入播放态。
	 */
	void openPlaybackFile();

	/**
	 * @brief 载入内置示例数据（帧数取自示例帧数下拉框，30 fps），无需选择文件。
	 * @return 实际载入的总帧数。
	 */
	int loadDemoPlayback();

	/**
	 * @brief 让「载入示例」按钮文案跟随示例帧数下拉框。
	 */
	void updateDemoButtonText();

	/**
	 * @brief 按时间轴当前帧号刷新外部帧内容标签（含背景色渐变与帧号文本）。
	 */
	void refreshFrameView();

	CarbonUITimeline* timeline_ = nullptr; ///< 时间轴控件（objectName: carbonUITimeline）。
	QLabel* labelHint_ = nullptr;          ///< 页面说明文字（objectName: labelTimelineHint）。
	QGroupBox* groupBoxFrame_ = nullptr;   ///< 外部帧内容分组框。
	QLabel* frameView_ = nullptr;          ///< 外部帧内容标签（objectName: labelFrameView）。
	QPushButton* buttonOpenFile_ =
	    nullptr;                        ///< 打开文件按钮（objectName: buttonOpenTimelineFile）。
	QPushButton* buttonDemo_ = nullptr; ///< 载入示例按钮（objectName: buttonLoadDemoTimeline）。
	QComboBox* comboDemoFrames_ =
	    nullptr; ///< 示例帧数下拉框（objectName: comboDemoTimelineFrames）。
};

#endif // CARBONUI_APP_TIMELINEPAGE_H
