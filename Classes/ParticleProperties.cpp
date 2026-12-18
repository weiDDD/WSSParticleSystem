#include "ParticleUiView.h"
#include "FileCenter.h"
using namespace ui;

void ParticleUiView::setTailProPanelVisible(bool visible) {
	seekByName(singleRootNode, "tailProPanel")->setVisible(visible);
	seekByName(singleRootNode, "tailProPanel")->setTouchEnabled(visible);

	if (visible) {
		if (!tailSpriteList) {
			//----- 参考图片的下拉框
			LabelTTF* initLabel = LabelTTF::create("tailSprite", "Arial", 22);
			//设置显示栏目的size  
			auto textureSprite = seekByName(singleRootNode, "tail_tex_sprite");
			Size size = CCSizeMake(textureSprite->getContentSize().width * textureSprite->getScaleX(), textureSprite->getContentSize().height  * textureSprite->getScaleY());
			tailSpriteList = DropDownList::create(initLabel, size, tailSpriteNames.size() + 1);
			tailSpriteList->setPosition(textureSprite->getPositionX() - size.width / 2, textureSprite->getPositionY() - size.height / 2);
			tailSpriteList->setSwallowsTouches(true);
			textureSprite->getParent()->addChild(tailSpriteList, textureSprite->getLocalZOrder());

			////根据读出的纹理png文件的名字，来创建对应的label
			std::vector<std::string>::iterator texItor = tailSpriteNames.begin();
			while (texItor != tailSpriteNames.end()) {
				auto label = LabelTTF::create((*texItor), "Arial", 22);
				tailSpriteList->addLabel(label);
				texItor++;
			}
			tailSpriteList->setName("tailSpriteList");
			tailSpriteList->setItemCallBack(CC_CALLBACK_2(ParticleUiView::onDropDownList, this, tailSpriteList));

			if (tailSpriteNames.size() > 0) {
				tailSpriteList->setSelectedIndexByString(tailSpriteNames.at(0));
			}
		}
		// 复选框
		if (nowEditingSignalPar->_tailPro.isActive) {
			((CheckBox*)seekByName(singleRootNode, "tail_active_checkbox"))->setSelectedState(true);
		}
		else {
			((CheckBox*)seekByName(singleRootNode, "tail_active_checkbox"))->setSelectedState(false);
		}

		tailSpriteList->setSelectedIndexByString(nowEditingSignalPar->_tailPro.tailName);

		char fadeStr[20];
		sprintf(fadeStr, "%.2f", nowEditingSignalPar->_tailPro.fade);
		((ExEditBox*)seekByName(singleRootNode, "tail_fade_input"))->setText(fadeStr);

		char minSegStr[20];
		sprintf(minSegStr, "%.2f", nowEditingSignalPar->_tailPro.minSeg);
		((ExEditBox*)seekByName(singleRootNode, "tail_minSeg_input"))->setText(minSegStr);

		char strokeStr[20];
		sprintf(strokeStr, "%.2f", nowEditingSignalPar->_tailPro.stroke);
		((ExEditBox*)seekByName(singleRootNode, "tail_stroke_input"))->setText(strokeStr);

		seekByName(singleRootNode, "tail_color_sprite")->setColor(nowEditingSignalPar->_tailPro.color);
		
	}
}

// 设置 fireProLayer 的显示和隐藏，同时设置其中的slider的触摸开启和隐藏
void ParticleUiView::setFireProLayerVisible(bool visible) {
	// 设置fireProLayer层中的slider不起作用 或 起作用
	((ExSlider*)seekByName(singleRootNode, "maxParNum_Slider"))->setEnabled(visible);
	((ExSlider*)seekByName(singleRootNode, "duration_Slider"))->setEnabled(visible);
	((ExSlider*)seekByName(singleRootNode, "fireRate_Slider"))->setEnabled(visible);
	((ExSlider*)seekByName(singleRootNode, "preFire_Slider"))->setEnabled(visible);
	((ExSlider*)seekByName(singleRootNode, "fireDelay_Slider"))->setEnabled(visible);
	if (nowEditingSignalPar && nowEditingSignalPar->_fireArea.fAreaType == fireAreaType::rect && visible == true) {
		((ExSlider*)seekByName(singleRootNode, "rectModeOutWidth_Slider"))->setEnabled(visible);
		((ExSlider*)seekByName(singleRootNode, "rectModeInWidthSlider"))->setEnabled(visible);
		((ExSlider*)seekByName(singleRootNode, "rectModeOutHeight_Slider"))->setEnabled(visible);
		((ExSlider*)seekByName(singleRootNode, "rectModeInHeightSlider"))->setEnabled(visible);
	}
	if (nowEditingSignalPar && nowEditingSignalPar->_fireArea.fAreaType == fireAreaType::circle && visible == true) {
		((ExSlider*)seekByName(singleRootNode, "circleModeOutRadius_Slider"))->setEnabled(visible);
		((ExSlider*)seekByName(singleRootNode, "circleModeInRadiusSlider"))->setEnabled(visible);
	}
	if (nowEditingSignalPar && nowEditingSignalPar->_fireArea.fAreaType == fireAreaType::polygon && visible == true) {
		((ExSlider*)seekByName(singleRootNode, "edgeFireWidth_Slider"))->setEnabled(visible);
	}
	if (nowEditingSignalPar && nowEditingSignalPar->_fireArea.fAreaType == fireAreaType::lines && visible == true) {
		((ExSlider*)seekByName(singleRootNode, "edgeFireWidth_Slider"))->setEnabled(visible);
	}

	if(!visible){
		((ExSlider*)seekByName(singleRootNode, "rectModeOutWidth_Slider"))->setEnabled(visible);
		((ExSlider*)seekByName(singleRootNode, "rectModeInWidthSlider"))->setEnabled(visible);
		((ExSlider*)seekByName(singleRootNode, "rectModeOutHeight_Slider"))->setEnabled(visible);
		((ExSlider*)seekByName(singleRootNode, "rectModeInHeightSlider"))->setEnabled(visible);
		((ExSlider*)seekByName(singleRootNode, "circleModeOutRadius_Slider"))->setEnabled(visible);
		((ExSlider*)seekByName(singleRootNode, "circleModeInRadiusSlider"))->setEnabled(visible);
		((ExSlider*)seekByName(singleRootNode, "edgeFireWidth_Slider"))->setEnabled(visible);
	}

	seekByName(singleRootNode, "fireProLayer")->setVisible(visible);
	seekByName(singleRootNode, "fireProLayer")->setTouchEnabled(visible);

}


// 显示 粒子发射开始时的属性面板
void ParticleUiView::showFireStartProValuePanel(singleProType proType, emitterPropertyType type, bool isInitValue /*= false*/ ) {
	nowSelectedSingleProType = proType;

	seekByName(singleRootNode, "fireStartProValuePanel")->setVisible(true);
	seekByName(singleRootNode, "titleTypePanel")->setVisible(true);
	CCDictionary* namesXML = CCDictionary::createWithContentsOfFile("singleProTypeStrings.xml");
	int index = (int)proType;
	char key[20];
	sprintf(key, "name%d", index);
	auto nameKey = namesXML->valueForKey(key);
	std::string name = nameKey->getCString();

	((Text*)seekByName(singleRootNode, "titleWord_fireStart"))->setString(name);
	((Text*)seekByName(singleRootNode, "titleWord_fireStart"))->setColor(Color3B(255, 255, 0));

	emitterPropertyType targetType = type;
	//emitterVarietyValue nowEditingEmitterVarietyValue;
	
	if (nowSelectedSingleProType == singleProType::life_fireStart) {
		nowEditingEmitterVarietyValue = &nowEditingSignalPar->_life;
	}
	else if (nowSelectedSingleProType == singleProType::speed_fireStart) {
		nowEditingEmitterVarietyValue = &nowEditingSignalPar->_startMoveSpeed;
	}
	else if (nowSelectedSingleProType == singleProType::acc_fireStart) {
		nowEditingEmitterVarietyValue = &nowEditingSignalPar->_startMoveAcc;
	}
	else if (nowSelectedSingleProType == singleProType::moveAngle_fireStart) {
		nowEditingEmitterVarietyValue = &nowEditingSignalPar->_startMoveAngle;
	}
	else if (nowSelectedSingleProType == singleProType::moveAngleSpeed_fireStart) {
		nowEditingEmitterVarietyValue = &nowEditingSignalPar->_startMoveAngleSpeed;
	}
	else if (nowSelectedSingleProType == singleProType::gravityX_fireStart) {
		nowEditingEmitterVarietyValue = &nowEditingSignalPar->_startGravityX;
	}
	else if (nowSelectedSingleProType == singleProType::gravityY_fireStart) {
		nowEditingEmitterVarietyValue = &nowEditingSignalPar->_startGravityY;
	}
	else if (nowSelectedSingleProType == singleProType::size_fireStart) {
		nowEditingEmitterVarietyValue = &nowEditingSignalPar->_startSize;
	}
	else if (nowSelectedSingleProType == singleProType::rotation_fireStart) {
		nowEditingEmitterVarietyValue = &nowEditingSignalPar->_startRotation;
	}
	else if (nowSelectedSingleProType == singleProType::rotationSpeed_fireStart) {
		nowEditingEmitterVarietyValue = &nowEditingSignalPar->_startRotationSpeed;
	}
	else if (nowSelectedSingleProType == singleProType::skewX_fireStart) {
		nowEditingEmitterVarietyValue = &nowEditingSignalPar->_startSkewX;
	}
	else if (nowSelectedSingleProType == singleProType::skewXSpeed_fireStart) {
		nowEditingEmitterVarietyValue = &nowEditingSignalPar->_startSkewXSpeed;
	}
	else if (nowSelectedSingleProType == singleProType::skewY_fireStart) {
		nowEditingEmitterVarietyValue = &nowEditingSignalPar->_startSkewY;
	}
	else if (nowSelectedSingleProType == singleProType::skewYSpeed_fireStart) {
		nowEditingEmitterVarietyValue = &nowEditingSignalPar->_startSkewYSpeed;
	}
	else if (nowSelectedSingleProType == singleProType::alpha_fireStart) {
		nowEditingEmitterVarietyValue = &nowEditingSignalPar->_startAlpha;
	}
	/*else if (nowSelectedSingleProType == singleProType::color_fireStart) {
		targetEmitterPro = nowEditingSignalPar->_startColor;
	}*/
	
	if (isInitValue) {
		
		/*if (nowEditingEmitterVarietyValue->pType == emitterPropertyType::none) {
			nowEditingEmitterVarietyValue->pType = emitterPropertyType::oneConstant;
		}*/
		targetType = nowEditingEmitterVarietyValue->pType;
	}
	else {
		nowEditingEmitterVarietyValue->pType = targetType;
	}

	if (targetType == emitterPropertyType::oneConstant) { 
		seekByName(singleRootNode, "oneValuePanel")->setTouchEnabled(false);
		seekByName(singleRootNode, "oneValuePanel")->setSwallowTouches(true);  
		seekByName(singleRootNode, "oneValuePanel")->setVisible(true);
		
		seekByName(singleRootNode, "randTwoPanel")->setVisible(false);
		seekByName(singleRootNode, "moreValuePanel")->setVisible(false);
		seekByName(singleRootNode, "curveValuePanel_fireStart")->setVisible(false);

		((ExSlider*)seekByName(singleRootNode, "oneValue_Slider"))->setEnabled(true);
		((ExSlider*)seekByName(singleRootNode, "randValue1_Slider"))->setEnabled(false);
		((ExSlider*)seekByName(singleRootNode, "randValue2_Slider"))->setEnabled(false);

		fireStartProValueType->onClose();
		fireStartProValueType->setSelectedIndex(0);

		// 初始化值
		if (isInitValue) {
			((ExSlider*)seekByName(singleRootNode, "oneValue_Slider"))->setMaximumValueWithoutSetValue(100);
			((ExSlider*)seekByName(singleRootNode, "oneValue_Slider"))->setMinimumValueWithoutSetValue(0);
		}
		setSliderValueWithMaxMin(*((ExSlider*)seekByName(singleRootNode, "oneValue_Slider")), nowEditingEmitterVarietyValue->constValue);

		this->hideMoreConstantWidgetVec();
		this->hideFireStartCurvePoints();
	}
	else if (targetType == emitterPropertyType::randBetweenTwoConst) {
		seekByName(singleRootNode, "oneValuePanel")->setVisible(false);
		seekByName(singleRootNode, "oneValuePanel")->setTouchEnabled(false);
		seekByName(singleRootNode, "randTwoPanel")->setVisible(true);
		seekByName(singleRootNode, "moreValuePanel")->setVisible(false);
		seekByName(singleRootNode, "curveValuePanel_fireStart")->setVisible(false);

		((ExSlider*)seekByName(singleRootNode, "oneValue_Slider"))->setEnabled(false);
		((ExSlider*)seekByName(singleRootNode, "randValue1_Slider"))->setEnabled(true);
		((ExSlider*)seekByName(singleRootNode, "randValue2_Slider"))->setEnabled(true);

		fireStartProValueType->onClose();
		fireStartProValueType->setSelectedIndex(1);

		// 初始化值
		if (isInitValue) {
			((ExSlider*)seekByName(singleRootNode, "randValue1_Slider"))->setMaximumValueWithoutSetValue(100);
			((ExSlider*)seekByName(singleRootNode, "randValue1_Slider"))->setMinimumValueWithoutSetValue(0);
			((ExSlider*)seekByName(singleRootNode, "randValue2_Slider"))->setMaximumValueWithoutSetValue(100);
			((ExSlider*)seekByName(singleRootNode, "randValue2_Slider"))->setMinimumValueWithoutSetValue(0);
		}
		setSliderValueWithMaxMin(*((ExSlider*)seekByName(singleRootNode, "randValue1_Slider")), nowEditingEmitterVarietyValue->randConst1);
		setSliderValueWithMaxMin(*((ExSlider*)seekByName(singleRootNode, "randValue2_Slider")), nowEditingEmitterVarietyValue->randConst2);

		this->hideMoreConstantWidgetVec();
		this->hideFireStartCurvePoints();
	}
	else if (targetType == emitterPropertyType::moreConstant) {
		seekByName(singleRootNode, "oneValuePanel")->setVisible(false);
		seekByName(singleRootNode, "oneValuePanel")->setTouchEnabled(false);
		seekByName(singleRootNode, "randTwoPanel")->setVisible(false);
		seekByName(singleRootNode, "moreValuePanel")->setVisible(true);
		seekByName(singleRootNode, "curveValuePanel_fireStart")->setVisible(false);

		((ExSlider*)seekByName(singleRootNode, "oneValue_Slider"))->setEnabled(false);
		((ExSlider*)seekByName(singleRootNode, "randValue1_Slider"))->setEnabled(false);
		((ExSlider*)seekByName(singleRootNode, "randValue2_Slider"))->setEnabled(false);

		fireStartProValueType->onClose();
		fireStartProValueType->setSelectedIndex(2);

		// 初始化值
		((ExEditBox*)seekByName(singleRootNode, "moreValue_addInput"))->setText("0.0");
		this->hideMoreConstantWidgetVec();
		this->showMoreConstantWidgetVec(nowEditingEmitterVarietyValue->constValues);

		this->hideFireStartCurvePoints();
	}
	else if (targetType == emitterPropertyType::curve) {
		seekByName(singleRootNode, "oneValuePanel")->setVisible(false);
		seekByName(singleRootNode, "oneValuePanel")->setTouchEnabled(false);
		seekByName(singleRootNode, "randTwoPanel")->setVisible(false);
		seekByName(singleRootNode, "moreValuePanel")->setVisible(false);
		seekByName(singleRootNode, "curveValuePanel_fireStart")->setVisible(true);

		((ExSlider*)seekByName(singleRootNode, "oneValue_Slider"))->setEnabled(false);
		((ExSlider*)seekByName(singleRootNode, "randValue1_Slider"))->setEnabled(false);
		((ExSlider*)seekByName(singleRootNode, "randValue2_Slider"))->setEnabled(false);

		fireStartProValueType->onClose();
		fireStartProValueType->setSelectedIndex(3);

		this->hideMoreConstantWidgetVec();

		// 初始化值
		if (nowEditingEmitterVarietyValue->mCurveLine.pointNum == 0) {
			nowEditingEmitterVarietyValue->mCurveLine.pointNum = 2;
			auto point1 = &nowEditingEmitterVarietyValue->mCurveLine.points[0];
			point1->x = 0;
			point1->y = 0;
			point1->z = 0;
			auto point2 = &nowEditingEmitterVarietyValue->mCurveLine.points[1];
			point2->x = 1;
			point2->y = 10;
			point2->z = 0;

		}
		 
		this->hideFireStartCurvePoints();
		this->showFireStartCurvePoints();
	}


}
void ParticleUiView::hideFireStartProValuePanel() {
	nowSelectedSingleProType = singleProType::singleProTypeNone;
	seekByName(singleRootNode, "fireStartProValuePanel")->setVisible(false);
	seekByName(singleRootNode, "oneValuePanel")->setVisible(false);
	seekByName(singleRootNode, "randTwoPanel")->setVisible(false);
	seekByName(singleRootNode, "moreValuePanel")->setVisible(false);
	seekByName(singleRootNode, "curveValuePanel_fireStart")->setVisible(false);

	((ExSlider*)seekByName(singleRootNode, "oneValue_Slider"))->setEnabled(false);
	((ExSlider*)seekByName(singleRootNode, "randValue1_Slider"))->setEnabled(false);
	((ExSlider*)seekByName(singleRootNode, "randValue2_Slider"))->setEnabled(false);

	nowEditingEmitterVarietyValue = nullptr;
	this->hideMoreConstantWidgetVec();
	this->hideFireStartCurvePoints();

	this->hideFireStartProColorValuePanel();

	seekByName(singleRootNode, "fireStartBtn_color")->setColor(Color3B(255, 255, 255));
	this->hideSetColorPanel();
}

// 显示和隐藏 发射时粒子 颜色 属性的值编辑面板 
void ParticleUiView::showFireStartProColorValuePanel(singleProType proType, emitterPropertyType type, bool isInitValue /*= false*/) {
	nowEditingEmitterColorValue = &nowEditingSignalPar->_startColor;
	
	if (!randColorLine) {
		auto showRandColorLine = seekByName(singleRootNode, "randColorLine");
		randColorLine = ShaderSprite::create("randColorLineShader.png");
		randColorLine->setShaderFile("randColorLine.vsh", "randColorLine.fsh");
		randColorLine->setPosition(Vec2(showRandColorLine->getContentSize().width*0.5, showRandColorLine->getContentSize().height*0.5));

		Color3B color1 = nowEditingEmitterColorValue->randColor1;
		Color3B color2 = nowEditingEmitterColorValue->randColor2;

		randColorLine->setVec3Arg("randColorLeft", Vec3(color1.r, color1.g, color1.b));
		randColorLine->setVec3Arg("randColorRight", Vec3(color2.r, color2.g, color2.b));

		showRandColorLine->addChild(randColorLine);
	}
	else {
		Color3B color1 = nowEditingEmitterColorValue->randColor1;
		Color3B color2 = nowEditingEmitterColorValue->randColor2;

		randColorLine->setVec3Arg("randColorLeft", Vec3(color1.r, color1.g, color1.b));
		randColorLine->setVec3Arg("randColorRight", Vec3(color2.r, color2.g, color2.b));
	}
	


	//
	this->hideSetColorPanel();

	nowSelectedSingleProType = proType;

	seekByName(singleRootNode, "fireStartProValuePanel")->setVisible(true);
	seekByName(singleRootNode, "titleTypePanel")->setVisible(true);
	CCDictionary* namesXML = CCDictionary::createWithContentsOfFile("singleProTypeStrings.xml");
	int index = (int)proType;
	char key[20];
	sprintf(key, "name%d", index);
	auto nameKey = namesXML->valueForKey(key);
	std::string name = nameKey->getCString();

	((Text*)seekByName(singleRootNode, "titleWord_fireStart"))->setString(name);
	((Text*)seekByName(singleRootNode, "titleWord_fireStart"))->setColor(Color3B(255, 255, 0));

	emitterPropertyType targetType = type;

	nowEditingEmitterVarietyValue = nullptr;
	

	if (isInitValue) {
		targetType = nowEditingEmitterColorValue->pType;
	}
	else {
		nowEditingEmitterColorValue->pType = targetType;
	}

	if (targetType == emitterPropertyType::oneConstant) {
		// oneColorValuePanel 这个面板，必须是 在ui编辑中 “交互” 选中

		seekByName(singleRootNode, "oneColorValuePanel")->setTouchEnabled(false);
		seekByName(singleRootNode, "oneColorValuePanel")->setVisible(true);
		seekByName(singleRootNode, "randTwoColorPanel")->setVisible(false);
		seekByName(singleRootNode, "moreColorValuePanel")->setVisible(false);
		seekByName(singleRootNode, "curveColorValuePanel_fireStart")->setVisible(false);

		seekByName(singleRootNode, "oneColorValueBtn")->setColor(nowEditingEmitterColorValue->constColor);

		seekByName(singleRootNode, "oneColorValueBtn")->setEnabled(true);

		fireStartProValueType->onClose();
		fireStartProValueType->setSelectedIndex(0);

		this->hideFireStartCurveColors();
		this->hideMoreColorWidgetVec();
	}
	else if (targetType == emitterPropertyType::randBetweenTwoConst) {
		seekByName(singleRootNode, "oneColorValuePanel")->setVisible(false);
		seekByName(singleRootNode, "randTwoColorPanel")->setVisible(true);
		seekByName(singleRootNode, "moreColorValuePanel")->setVisible(false);
		seekByName(singleRootNode, "curveColorValuePanel_fireStart")->setVisible(false);

		seekByName(singleRootNode, "randColor1")->setColor(nowEditingEmitterColorValue->randColor1);
		seekByName(singleRootNode, "randColor2")->setColor(nowEditingEmitterColorValue->randColor2);

		fireStartProValueType->onClose();
		fireStartProValueType->setSelectedIndex(1);

		this->hideFireStartCurveColors();
		this->hideMoreColorWidgetVec();
	}
	else if (targetType == emitterPropertyType::moreConstant) {
		seekByName(singleRootNode, "oneColorValuePanel")->setVisible(false);
		seekByName(singleRootNode, "randTwoColorPanel")->setVisible(false);
		seekByName(singleRootNode, "moreColorValuePanel")->setVisible(true);
		seekByName(singleRootNode, "curveColorValuePanel_fireStart")->setVisible(false);

		fireStartProValueType->onClose();
		fireStartProValueType->setSelectedIndex(2);

		this->hideFireStartCurveColors();
		this->hideMoreColorWidgetVec();
		this->showMoreColorWidgetVec(nowEditingEmitterColorValue->constColors);
	}
	else if (targetType == emitterPropertyType::curve) {
		seekByName(singleRootNode, "oneColorValuePanel")->setVisible(false);
		seekByName(singleRootNode, "randTwoColorPanel")->setVisible(false);
		seekByName(singleRootNode, "moreColorValuePanel")->setVisible(false);
		seekByName(singleRootNode, "curveColorValuePanel_fireStart")->setVisible(true);

		fireStartProValueType->onClose();
		fireStartProValueType->setSelectedIndex(3);

		this->hideMoreColorWidgetVec();

		if (!fireStartCurveColorLine) {
			auto curveColorValueShowLine = seekByName(singleRootNode, "curveColorValueShowLine");
			fireStartCurveColorLine = ShaderSprite::create("curveColorLineShader.png");
			fireStartCurveColorLine->setShaderFile("curveColorLine.vsh", "curveColorLine.fsh");
			fireStartCurveColorLine->setPosition(Vec2(curveColorValueShowLine->getContentSize().width*0.5, curveColorValueShowLine->getContentSize().height*0.5));

			curveColorValueShowLine->addChild(fireStartCurveColorLine);
		}

		// 初始化值
		if (nowEditingEmitterColorValue->curveColors.size() == 0) {
			colorCurvePoint color1;
			color1.x = 0.2;
			color1.colorY = Color3B(255, 255, 255);
			colorCurvePoint color2;
			color2.x = 0.8;
			color2.colorY = Color3B(255, 0, 255);

			nowEditingEmitterColorValue->curveColors.push_back(color1);
			nowEditingEmitterColorValue->curveColors.push_back(color2);
		}

		this->hideFireStartCurveColors();
		this->showFireStartCurveColors();
	}
}
void ParticleUiView::hideFireStartProColorValuePanel() {
	nowSelectedSingleProType = singleProType::singleProTypeNone;
	seekByName(singleRootNode, "fireStartProValuePanel")->setVisible(false);
	seekByName(singleRootNode, "oneColorValuePanel")->setVisible(false);
	seekByName(singleRootNode, "randTwoColorPanel")->setVisible(false);
	seekByName(singleRootNode, "moreColorValuePanel")->setVisible(false);
	seekByName(singleRootNode, "curveColorValuePanel_fireStart")->setVisible(false);

	this->hideSetColorPanel();

	this->hideFireStartCurveColors();
	if (fireStartCurveColorLine) {
		if (fireStartCurveColorLine->getParent()) {
			fireStartCurveColorLine->removeFromParent();
		}
		fireStartCurveColorLine = nullptr;
	}
}
void ParticleUiView::refreshFireStartProColorValuePanel() {
	if (nowSelectedSingleProType == singleProType::color_fireStart) {
		if (nowEditingEmitterColorValue->pType == emitterPropertyType::oneConstant) {
			nowEditingEmitterColorValue->constColor = seekByName(singleRootNode, "oneColorValueBtn")->getColor();
		}
		else if (nowEditingEmitterColorValue->pType == emitterPropertyType::randBetweenTwoConst) {
			auto randColor1 = seekByName(singleRootNode, "randColor1");
			auto randColor2 = seekByName(singleRootNode, "randColor2");
			if (nowEditingColorNode == randColor1) {
				nowEditingEmitterColorValue->randColor1 = randColor1->getColor();
			}
			else if (nowEditingColorNode == randColor2) { 
				nowEditingEmitterColorValue->randColor2 = randColor2->getColor();
			}

			Color3B color1 = nowEditingEmitterColorValue->randColor1;
			Color3B color2 = nowEditingEmitterColorValue->randColor2;

			randColorLine->setVec3Arg("randColorLeft", Vec3(color1.r, color1.g, color1.b));
			randColorLine->setVec3Arg("randColorRight", Vec3(color2.r, color2.g, color2.b));
		}
		else if (nowEditingEmitterColorValue->pType == emitterPropertyType::moreConstant) {
			if (nowEditingEmitterColorValue->constColors.size() == moreColorWidgetVec.size()) {
				for (int i = 0; i < nowEditingEmitterColorValue->constColors.size(); ++i) {
					nowEditingEmitterColorValue->constColors.at(i) = moreColorWidgetVec.at(i)->getChildByTag(9527)->getColor();

				}

			}
		}
		else if (nowEditingEmitterColorValue->pType == emitterPropertyType::curve) {
			this->refreshFireStartCurveColors();
		}

	}
}

void ParticleUiView::showSetColorPanel(bool isShowRandColor /*= false*/) {
	isOpenSetColorPanel = true;
	
	seekByName(singleRootNode, "setColorPanel")->setVisible(true);
	auto showColorRect = seekByName(singleRootNode, "showColorRect");
	auto showColorLine = seekByName(singleRootNode, "showColorLine");
	

	if (isShowRandColor) {
		seekByName(singleRootNode, "randColorPanel")->setVisible(true); 
	}
	else {
		seekByName(singleRootNode, "randColorPanel")->setVisible(false);
	}

	// 显示随机值
	if (isShowRandColor && nowEditingColorPoint) {
		char randColorR[20];
		sprintf(randColorR, "%.1f", nowEditingColorPoint->colorRand.x);
		((ExEditBox*)seekByName(singleRootNode, "randR_ColorInput"))->setText(randColorR);

		char randColorG[20];
		sprintf(randColorG, "%.1f", nowEditingColorPoint->colorRand.y);
		((ExEditBox*)seekByName(singleRootNode, "randG_ColorInput"))->setText(randColorG);

		char randColorB[20];
		sprintf(randColorB, "%.1f", nowEditingColorPoint->colorRand.z);
		((ExEditBox*)seekByName(singleRootNode, "randB_ColorInput"))->setText(randColorB);
	}

	// 创建颜色板 和 颜色条
	if (!colorRect) {
		
		colorRect = ShaderSprite::create("colorRectShader.png");
		colorRect->setShaderFile("colorRect.vsh", "colorRect.fsh");
		colorRect->setPosition(Vec2(showColorRect->getContentSize().width*0.5 , showColorRect->getContentSize().height*0.5));
		//Color3B color = nowEditingEmitterColorValue->constColor;
		//colorRect->setVec3Arg("rightTopColor",Vec3(color.r, color.g, color.b)); 
		colorRect->setVec3Arg("rightTopColor", Vec3(255, 0, 0));
		showColorRect->addChild(colorRect,1);
	}
	if (!colorLine) { 
		
		colorLine = ShaderSprite::create("colorLineShader.png");
		colorLine->setShaderFile("colorLine.vsh", "colorLine.fsh");
		colorLine->setPosition(Vec2(showColorLine->getContentSize().width*0.5, showColorLine->getContentSize().height*0.5));

		showColorLine->addChild(colorLine,1); 
	}
	


}
void ParticleUiView::hideSetColorPanel() {
	isOpenSetColorPanel = false;
	seekByName(singleRootNode, "setColorPanel")->setVisible(false);
	nowEditingColorPoint = nullptr;
}



void ParticleUiView::setLineColor(float posY) {
	Color3B startColor;
	Color3B endColor;
	float startY;
	float endY;

	auto showColorLine = seekByName(singleRootNode, "showColorLine");
	float cSizeHeight = showColorLine->getContentSize().height;

	if (posY >= 5.0 / 6.0 * cSizeHeight) {
		startColor = LINE_COLOR_6;
		endColor = LINE_COLOR_7;
		startY = 5.0 / 6.0 * cSizeHeight;
		endY = 6.0 / 6.0 * cSizeHeight;
	}
	else if (posY >= 4.0 / 6.0 * cSizeHeight) {
		startColor = LINE_COLOR_5;
		endColor = LINE_COLOR_6;
		startY = 4.0 / 6.0 * cSizeHeight;
		endY = 5.0 / 6.0 * cSizeHeight;
	}
	else if (posY >= 3.0 / 6.0 * cSizeHeight) {
		startColor = LINE_COLOR_4;
		endColor = LINE_COLOR_5;
		startY = 3.0 / 6.0 * cSizeHeight;
		endY = 4.0 / 6.0 * cSizeHeight;
	}
	else if (posY >= 2.0 / 6.0 * cSizeHeight) {
		startColor = LINE_COLOR_3;
		endColor = LINE_COLOR_4;
		startY = 2.0 / 6.0 * cSizeHeight;
		endY = 3.0 / 6.0 * cSizeHeight;
	}
	else if (posY >= 1.0 / 6.0 * cSizeHeight) {
		startColor = LINE_COLOR_2;
		endColor = LINE_COLOR_3;
		startY = 1.0 / 6.0 * cSizeHeight;
		endY = 2.0 / 6.0 * cSizeHeight;
	}
	else if (posY >= 0.0 / 6.0 * cSizeHeight) {
		startColor = LINE_COLOR_1;
		endColor = LINE_COLOR_2;
		startY = 0.0 / 6.0 * cSizeHeight;
		endY = 1.0 / 6.0 * cSizeHeight;
	}

	Vec3 nowColor = Vec3(startColor.r + (posY - startY) / (endY - startY) * (endColor.r - startColor.r),
		startColor.g + (posY - startY) / (endY - startY) * (endColor.g - startColor.g),
		startColor.b + (posY - startY) / (endY - startY) * (endColor.b - startColor.b));

	lineColor = Vec3( roundf(nowColor.x) , roundf(nowColor.y), roundf(nowColor.z));

	colorRect->setVec3Arg("rightTopColor", Vec3(lineColor.x, lineColor.y, lineColor.z));

	auto showRectColor = seekByName(singleRootNode, "showColorRect");

	auto rectColorPtr = seekByName(singleRootNode, "showColorRectPointer");
	Vec2 rectColorPtrPos = rectColorPtr->getPosition();
	Vec2 offsetPos = Vec2(rectColorPtrPos.x - showRectColor->getPositionX() + showRectColor->getContentSize().width/2 , rectColorPtrPos.y - showRectColor->getPositionY() + showRectColor->getContentSize().height / 2);

	this->setRectColor(offsetPos);
}
void ParticleUiView::setRectColor(Vec2 pos, Color3B* realColor) {
	auto showRectColor = seekByName(singleRootNode, "showColorRect");
	Vec2 realPos = Vec2(pos.x / showRectColor->getContentSize().width , (showRectColor->getContentSize().height - pos.y) / showRectColor->getContentSize().height);

	Vec3 nowColorX = Vec3(255.0 + realPos.x * (lineColor.x - 255.0), 255.0 + realPos.x * (lineColor.y - 255.0), 255.0 + realPos.x * (lineColor.z - 255.0));
	Vec3 nowColor = Vec3(nowColorX.x + realPos.y * (0.0 - nowColorX.x), nowColorX.y + realPos.y * (0.0 - nowColorX.y), nowColorX.z + realPos.y * (0.0 - nowColorX.z));

	rectColor = nowColor;

	seekByName(singleRootNode, "nowColor")->setColor(Color3B(rectColor.x , rectColor.y , rectColor.z));

	Color3B colroTem;
	if (realColor) {
		colroTem = Color3B(realColor->r, realColor->g, realColor->b);
		rectColor = Vec3(realColor->r, realColor->g, realColor->b);
	}
	else {
		colroTem = Color3B(rectColor.x, rectColor.y, rectColor.z);
	}

	char colorR[20];
	sprintf(colorR, "%.1f" , (float)colroTem.r);
	((ExEditBox*)seekByName(singleRootNode, "R_ColorInput"))->setText(colorR);
	char colorG[20];
	sprintf(colorG, "%.1f", (float)colroTem.g);
	((ExEditBox*)seekByName(singleRootNode, "G_ColorInput"))->setText(colorG);
	char colorB[20];
	sprintf(colorB, "%.1f", (float)colroTem.b);
	((ExEditBox*)seekByName(singleRootNode, "B_ColorInput"))->setText(colorB);

}

// 根据输入的rgb值来设置 rectPointer 和 linePointer 的位置
void ParticleUiView::setPointerPosByRGB(Color3B color) {
	// 原理:rgb 转 hsb
	float hue;            // 色相
	float saturation;     // 饱和度  相当于 x 坐标
	float brightness;     // 亮度    相当于 y 坐标
	
	float maxColor = max(max(color.r, color.g), color.b);
	float minColor = min(min(color.r, color.g), color.b);
	if (maxColor == minColor) { 
		hue = 0; // 0 度
	}
	else if (maxColor == color.r) {
		if (color.g >= color.b) {
			hue = (60 * (color.g - color.b) / (maxColor - minColor)) + 0;
		}
		else if (color.g < color.b) {
			hue = (60 * (color.g - color.b) / (maxColor - minColor)) + 360;
		}
		while (hue < 0) {
			hue += 360;
		}
	}
	else if (maxColor == color.g) {
		hue = 60 * (color.b - color.r) / (maxColor - minColor) + 120;
	}
	else if (maxColor == color.b) {
		hue = 60 * (color.r - color.g) / (maxColor - minColor) + 240;
	}

	hue = floorf(hue);

	brightness = maxColor / 255.0;

	saturation = (maxColor - minColor) / maxColor;


	// 设置linePointer的位置
	float linePointerHeight;

	auto showColorLine = seekByName(singleRootNode, "showColorLine");
	Vec2 showColorLinePos = showColorLine->getPosition();
	float showColorLineHeight = showColorLine->getContentSize().height;

	linePointerHeight = hue / 360 * showColorLineHeight;
	
	auto lineColorPtr = seekByName(singleRootNode, "showColorLinePointer");
	lineColorPtr->setPositionY(showColorLinePos.y - showColorLineHeight/2 + linePointerHeight);
	
	this->setLineColor(linePointerHeight );

	
	// 设置rectPointer的位置
	auto showRectColor = seekByName(singleRootNode, "showColorRect");
	Vec2 showRectColorPos = showRectColor->getPosition();
	Size showRectSize = showRectColor->getContentSize();
	Vec2 rectPointerPos = Vec2((saturation*showRectSize.width), (brightness*showRectSize.height));

	auto rectColorPtr = seekByName(singleRootNode, "showColorRectPointer");
	rectColorPtr->setPosition(Vec2(showRectColorPos.x - showRectSize.width / 2 + rectPointerPos.x, showRectColorPos.y - showRectSize.height / 2 + rectPointerPos.y));
	this->setRectColor(rectPointerPos , &color);
}

////---- 多个颜色之中的随机颜色
void ParticleUiView::showMoreColorWidgetVec(std::vector<Color3B>& vec) {
	auto itor = vec.begin();
	int index = 0;
	while (itor != vec.end()) {
		this->addMoreColorWidgetVec((*itor));

		index++;
		itor++;
	}
}
void ParticleUiView::hideMoreColorWidgetVec() {
	auto itor = moreColorWidgetVec.begin();
	while (itor != moreColorWidgetVec.end()) {
		(*itor)->removeFromParent();

		itor++;
	}
	moreColorWidgetVec.clear();
}
void ParticleUiView::addMoreColorWidgetVec(Color3B color) {
	auto scrollView = (ScrollView*)seekByName(singleRootNode, "moreColorValueScrollView");
	Size scrollCSize = scrollView->getContentSize();
	scrollView->setTouchEnabled(true);
	scrollView->setBounceEnabled(true);



	auto item = ImageView::create("moreValueOneItem.png");
	item->setColor(Color3B(255, 134, 53));
	Size cSize = item->getContentSize();

	Size innerSize = Size(scrollCSize.width, (moreColorWidgetVec.size() + 1) * cSize.height);
	if (innerSize.height < scrollCSize.height) {
		innerSize.height = scrollCSize.height;
	}
	else {
		for (int i = 0; i < moreColorWidgetVec.size(); ++i) {
			moreColorWidgetVec.at(i)->setPositionY(innerSize.height - (i + 1) * cSize.height);
		}

	}
	scrollView->setInnerContainerSize(innerSize);



	item->setAnchorPoint(Vec2(0, 0));
	item->setPosition(Vec2(0, innerSize.height - (moreColorWidgetVec.size() + 1) * cSize.height));

	scrollView->addChild(item);
	scrollView->scrollToBottom(0.5, true);


	// 颜色 按钮
	auto colorBtn = ui::Button::create(
		"colorSprite.png",
		"colorSprite.png");
	
	colorBtn->setScaleX(80 / colorBtn->getContentSize().width);
	colorBtn->setScaleY(20 / colorBtn->getContentSize().height);
	colorBtn->setPosition(Vec2(55, 15));
	colorBtn->setSwallowTouches(false);
	colorBtn->setTag(9527);
	char name[20];
	sprintf(name, "%d", moreColorWidgetVec.size());
	colorBtn->setName(name);
	colorBtn->setColor(color);
	item->addChild(colorBtn);
	colorBtn->addTouchEventListener([this](Ref* pSender, Widget::TouchEventType eType) {
		if (eType == Widget::TouchEventType::ENDED) {
			nowEditingColorNode = (Widget*)pSender;
			int index = std::stoi( nowEditingColorNode->getName() );
			this->showSetColorPanel();
			this->setPointerPosByRGB(nowEditingColorNode->getColor());

		}
	});


	// 按钮
	auto subBtn = ImageView::create("sub.png");
	subBtn->setTouchEnabled(true);
	subBtn->setPosition(Vec2(123, 15));
	item->addChild(subBtn);

	subBtn->addTouchEventListener([this, item, scrollView](Ref* pSender, Widget::TouchEventType eType) {
		if (eType == Widget::TouchEventType::ENDED) {
			this->hideSetColorPanel();
			
			auto itor = this->moreColorWidgetVec.begin();
			int index = 0;
			while (itor != this->moreColorWidgetVec.end()) {
				if ((*itor) == item) {

					Size innerSize = Size(item->getContentSize().width, (this->moreColorWidgetVec.size() - 1) * item->getContentSize().height);
					if (innerSize.height < scrollView->getContentSize().height) {
						innerSize.height = scrollView->getContentSize().height;
					}
					scrollView->setInnerContainerSize(innerSize);

					float cHeight = item->getContentSize().height;
					(*itor)->removeFromParent();
					this->moreColorWidgetVec.erase(itor);

					auto itorTem = nowEditingEmitterColorValue->constColors.begin() + index;
					nowEditingEmitterColorValue->constColors.erase(itorTem);

					for (int i = 0; i < this->moreColorWidgetVec.size(); ++i) {
						this->moreColorWidgetVec.at(i)->setPositionY(innerSize.height - (i + 1) * cHeight);
						char name[20];
						sprintf(name, "%d", i);
						this->moreColorWidgetVec.at(i)->getChildByTag(9527)->setName(name);
					}


					break;
				}
				itor++;
				index++;
			}

		}
	});

	moreColorWidgetVec.push_back(item);
}

// -------------- 显示多个常值的ui列表
void ParticleUiView::showMoreConstantWidgetVec(std::vector<float>& vec) {
	auto itor = vec.begin();
	int index = 0;
	while (itor != vec.end()) {
		this->addMoreConstantWidgetVec((*itor));

		index++;
		itor++;
	}
}

void ParticleUiView::hideMoreConstantWidgetVec() {
	auto itor = moreConstantWidgetVec.begin();
	while (itor != moreConstantWidgetVec.end()) {
		(*itor)->removeFromParent();

		itor++;
	}
	moreConstantWidgetVec.clear();
}

void ParticleUiView::addMoreConstantWidgetVec(float value) {
	auto scrollView = (ScrollView*)seekByName(singleRootNode, "moreValueScrollView");
	Size scrollCSize = scrollView->getContentSize();
	scrollView->setTouchEnabled(true);
	scrollView->setBounceEnabled(true);
	
	

	auto item = ImageView::create("moreValueOneItem.png"); 
	item->setColor(Color3B(255,134,53));
	Size cSize = item->getContentSize();

	Size innerSize = Size(scrollCSize.width, (moreConstantWidgetVec.size() + 1) * cSize.height);
	if (innerSize.height < scrollCSize.height) {
		innerSize.height = scrollCSize.height;
	}
	else {
		for (int i = 0; i < moreConstantWidgetVec.size(); ++i) {
			moreConstantWidgetVec.at(i)->setPositionY(innerSize.height - (i+1) * cSize.height);
		}
	}
	scrollView->setInnerContainerSize(innerSize);


	 
	item->setAnchorPoint(Vec2(0, 0));
	item->setPosition(Vec2(0, innerSize.height - (moreConstantWidgetVec.size() + 1) * cSize.height));
	
	scrollView->addChild(item);
	scrollView->scrollToBottom(0.5, true);
	

	// 文本
	auto textEditBox = ExEditBox::create(Size(50, 28), ui::Scale9Sprite::create("editBg.png"));

	textEditBox->setAnchorPoint(Vec2(0.5,0.5));
	textEditBox->setPosition(Vec2(55,15));
	textEditBox->setInputMode(ExEditBox::InputMode::NUMERIC);
	textEditBox->setFontColor(Color3B::BLACK);
	textEditBox->setFontSize(20);
	char name[20];
	textEditBox->setTag(9527);
	sprintf(name, "moreConstant_%d", moreConstantWidgetVec.size());
	textEditBox->setName(name);
	textEditBox->setDelegate(this);
	item->addChild(textEditBox);

	char tex[20];
	sprintf(tex, "%.2f", value);
	textEditBox->setText(tex);

	// 按钮
	auto subBtn = ImageView::create("sub.png");
	subBtn->setTouchEnabled(true);
	subBtn->setPosition(Vec2(123,15));
	item->addChild(subBtn); 

	subBtn->addTouchEventListener([this, item , scrollView](Ref* pSender, Widget::TouchEventType eType) {
		if (eType == Widget::TouchEventType::ENDED) {
			auto itor = this->moreConstantWidgetVec.begin();
			int index = 0;
			while (itor != this->moreConstantWidgetVec.end()) {
				if ((*itor) == item) {
					
					Size innerSize = Size(item->getContentSize().width , (this->moreConstantWidgetVec.size() - 1) * item->getContentSize().height);
					if (innerSize.height < scrollView->getContentSize().height) {
						innerSize.height = scrollView->getContentSize().height;
					}
					scrollView->setInnerContainerSize(innerSize);

					float cHeight = item->getContentSize().height;
					(*itor)->removeFromParent();
					this->moreConstantWidgetVec.erase(itor);
					
					auto itorTem = nowEditingEmitterVarietyValue->constValues.begin() + index;
					nowEditingEmitterVarietyValue->constValues.erase(itorTem);

					for (int i = 0; i < this->moreConstantWidgetVec.size(); ++i) {
						this->moreConstantWidgetVec.at(i)->setPositionY(innerSize.height - (i + 1) * cHeight);
						char name[20];
						sprintf(name, "moreConstant_%d", i);
						this->moreConstantWidgetVec.at(i)->getChildByTag(9527)->setName(name);
					}

					
					break;
				}
				itor++;
				index++;
			}

		}
	});

	moreConstantWidgetVec.push_back(item);

}

//////***************************** 发射时粒子属性的 曲线数据 相关 *****************************
