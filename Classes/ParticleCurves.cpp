#include "ParticleUiView.h"
#include "FileCenter.h"
using namespace ui;

void ParticleUiView::showFireStartCurvePoints() {
	isOpenFireStartCurvePanel = true;

	auto curvePoints = &nowEditingEmitterVarietyValue->mCurveLine; 
	//auto itor = curvePoints.begin();
	
	auto curvePanel = seekByName(singleRootNode, "curveMap_fireStart"); 
	curvePanel->setSwallowTouches(true);
	Size curvePanelSize = curvePanel->getContentSize();
	Vec2 curvePanelPos = Vec2(curvePanelSize.width / 2, curvePanelSize.height / 2);
	// 找到最大高度
	fireStartCurvePointMaxHeight = 0;
	for (int i = 0; i < curvePoints->pointNum; ++i) {
		if (fabsf(curvePoints->points[i].y) > fireStartCurvePointMaxHeight) {
			fireStartCurvePointMaxHeight = curvePoints->points[i].y * (curvePoints->points[i].y / fabsf(curvePoints->points[i].y));
		}
	}

	// 文本设置
	char maxStr[20];
	char minStr[20];
	char durationStr[20];
	sprintf(maxStr, "%.2f", fireStartCurvePointMaxHeight);
	sprintf(minStr, "-%.2f", fireStartCurvePointMaxHeight);
	sprintf(durationStr, "%.2f", nowEditingSignalPar->_duration);
	((ExEditBox*)seekByName(singleRootNode, "topYInput_fireStart"))->setText(maxStr);
	((Text*)seekByName(singleRootNode, "downYWord_fireStart"))->setString(minStr);
	((Text*)seekByName(singleRootNode, "rightXWord_fireStart"))->setString(durationStr);

	// 加点
	//itor = curvePoints.begin();
	//while (itor != curvePoints.end()) {

	for (int i = 0; i < curvePoints->pointNum; ++i) {
		auto itor = &curvePoints->points[i];
		Vec2 inPanelPos = Vec2(curvePanelPos.x - curvePanelSize.width/2 + itor->x * curvePanelSize.width , curvePanelPos.y + (itor->y / fireStartCurvePointMaxHeight) * curvePanelSize.height/2 );
		
		// 加一个 在曲线面板中的点 按钮
		auto curvePoint = ui::Button::create(
			"coord_point1.png",
			"coord_point2.png");

		curvePoint->setPosition(inPanelPos);
		fireStartCurvePointBtnVec.push_back(curvePoint);
		curvePoint->setSwallowTouches(false);
		curvePanel->addChild(curvePoint);
		curvePoint->addTouchEventListener(CC_CALLBACK_2(ParticleUiView::fireStartCurvePointCall, this));

	}

	// 加线 ，连接点的线 ， 
	
	for (int i = 0; i < fireStartCurvePointBtnVec.size()-1; ++i) {
		auto lineSprite = Sprite::create("coord_line.png");
		curvePanel->addChild(lineSprite);

		Vec2 point1 = fireStartCurvePointBtnVec.at(i)->getPosition();
		Vec2 point2 = fireStartCurvePointBtnVec.at(i+1)->getPosition();
		Vec2 realPos = Vec2( point1.x + (point2.x - point1.x)/2 , point1.y + (point2.y - point1.y) / 2);

		float angle = Vec2(point1.x - point2.x, point1.y - point2.y).getAngle() / P_PI * 180;
		float dis = point1.getDistance(point2);

		lineSprite->setScaleX(dis / lineSprite->getContentSize().width);
		lineSprite->setScaleY(1 / lineSprite->getContentSize().height);
		lineSprite->setPosition(realPos);
		lineSprite->setRotation(-angle);
		
		fireStartCurveLines.push_back(lineSprite);

	}

	// 加 随机值的 编辑框
	for (int i = 0; i < fireStartCurvePointBtnVec.size(); ++i) {
		Vec2 point = fireStartCurvePointBtnVec.at(i)->getPosition();
		// 加随机值的编辑框
		auto editBox = ExEditBox::create(Size(35, 25), ui::Scale9Sprite::create("editBg.png"));
		editBox->setAnchorPoint(Vec2(0.5, 0));
		editBox->setPosition(Vec2(point.x, curvePanelSize.height + 5));
		editBox->setInputMode(ExEditBox::InputMode::NUMERIC);
		editBox->setFontColor(Color3B::BLACK);
		editBox->setFontSize(20);
		char name[50];
		sprintf(name , "fireStartCurveRandEditBox_%d" , i);
		editBox->setName(name);
		char value[20];
		sprintf(value, "%.2f", curvePoints->points[i].z); // curvePoints.at(i).z);
		editBox->setText(value);
		editBox->setDelegate(this);
		curvePanel->addChild(editBox);

		fireStartCurveRandEditBoxVec.push_back(editBox);
	}

	// 加 连接 随机值编辑框 的线
	for (int i = 0; i < fireStartCurvePointBtnVec.size(); ++i) {
		auto lineSprite = Sprite::create("coord_xu_line.png");
		curvePanel->addChild(lineSprite);

		
		Vec2 point = fireStartCurvePointBtnVec.at(i)->getPosition();
		float angle = 90;
		float dis = curvePanelSize.height - point.y;

		Vec2 realPos = Vec2(point.x , point.y + dis / 2);

		lineSprite->setScaleX(dis / lineSprite->getContentSize().width);
		lineSprite->setScaleY(2 / lineSprite->getContentSize().height);
		lineSprite->setColor(Color3B(255,80,0));
		lineSprite->setPosition(realPos);
		lineSprite->setRotation(-angle);

		fireStartCurveRandLines.push_back(lineSprite);
	}

}

void ParticleUiView::hideFireStartCurvePoints() {
	isOpenFireStartCurvePanel = false;

	// 删点按钮
	auto itor = fireStartCurvePointBtnVec.begin();
	while (itor != fireStartCurvePointBtnVec.end()) {
		(*itor)->removeFromParent();

		itor++;
	}
	fireStartCurvePointBtnVec.clear();

	// 删 连接点的线
	auto itor2 = fireStartCurveLines.begin();
	while (itor2 != fireStartCurveLines.end()) {
		(*itor2)->removeFromParent();

		itor2++;
	}
	fireStartCurveLines.clear();

	// 删随机值的编辑框
	auto itor3 = fireStartCurveRandEditBoxVec.begin();
	while (itor3 != fireStartCurveRandEditBoxVec.end()) {
		(*itor3)->removeFromParent();

		itor3++;
	}
	fireStartCurveRandEditBoxVec.clear();

	// 删连接 随机值编辑框的 线
	auto itor4 = fireStartCurveRandLines.begin();
	while (itor4 != fireStartCurveRandLines.end()) {
		(*itor4)->removeFromParent();

		itor4++;
	}
	fireStartCurveRandLines.clear();
}

void ParticleUiView::addFireStartCurvePoints(Vec2 pos) {
    if (!nowEditingEmitterVarietyValue || nowEditingEmitterVarietyValue->mCurveLine.pointNum>=MAX_CURVE_NUM) return;
	auto curvePanel = seekByName(singleRootNode, "curveMap_fireStart");
	Size curvePanelSize = seekByName(singleRootNode, "curveMap_fireStart")->getContentSize();
	Vec2 curvePanelPos = curvePanel->convertToWorldSpace(Vec2::ZERO);

	Vec2 inPanelPos = Vec2(pos.x - curvePanelPos.x  , pos.y - curvePanelPos.y );

	Vec2 value = Vec2(inPanelPos.x / curvePanelSize.width , (inPanelPos.y - curvePanelSize.height / 2) / (curvePanelSize.height/2) * fireStartCurvePointMaxHeight);
	
	// 找到正确的位置插入
	int size = fireStartCurvePointBtnVec.size();
	for (int i = 1; i < size; ++i) {
		if (inPanelPos.x <= fireStartCurvePointBtnVec.at(i)->getPositionX()) {
			auto curvePoint = ui::Button::create(
				"coord_point1.png",
				"coord_point2.png");

			curvePoint->setPosition(inPanelPos);
			curvePoint->setSwallowTouches(false);
			curvePanel->addChild(curvePoint);
			curvePoint->addTouchEventListener(CC_CALLBACK_2(ParticleUiView::fireStartCurvePointCall, this));
			
			fireStartCurvePointBtnVec.insert(fireStartCurvePointBtnVec.begin() + i ,curvePoint);
			//nowEditingEmitterVarietyValue->curvePoints.insert(nowEditingEmitterVarietyValue->curvePoints.begin() + i , Vec3(value.x , value.y , 0));

			auto& line=nowEditingEmitterVarietyValue->mCurveLine;
            for (int j=line.pointNum;j>i;--j) line.points[j]=line.points[j-1];
            ++line.pointNum;
            auto itor=&line.points[i];
			itor->x = value.x;
			itor->y = value.y;
			itor->z = 0;

			break;
		}

	}
	auto lineItor = fireStartCurveLines.begin();
	while (lineItor != fireStartCurveLines.end()) {
		(*lineItor)->removeFromParent();
		lineItor++;
	}
	fireStartCurveLines.clear();
	// 删随机值的编辑框
	auto randEditBoxItor = fireStartCurveRandEditBoxVec.begin();
	while (randEditBoxItor != fireStartCurveRandEditBoxVec.end()) {
		(*randEditBoxItor)->removeFromParent();
		randEditBoxItor++;
	}
	fireStartCurveRandEditBoxVec.clear();

	// 删连接 随机值编辑框的 线
	auto randLineItor = fireStartCurveRandLines.begin();
	while (randLineItor != fireStartCurveRandLines.end()) {
		(*randLineItor)->removeFromParent();
		randLineItor++;
	}
	fireStartCurveRandLines.clear();

	// 加线
	for (int i = 0; i < fireStartCurvePointBtnVec.size() - 1; ++i) {
		auto lineSprite = Sprite::create("coord_line.png");
		curvePanel->addChild(lineSprite);

		Vec2 point1 = fireStartCurvePointBtnVec.at(i)->getPosition();
		Vec2 point2 = fireStartCurvePointBtnVec.at(i + 1)->getPosition();
		Vec2 realPos = Vec2(point1.x + (point2.x - point1.x) / 2, point1.y + (point2.y - point1.y) / 2);

		float angle = Vec2(point1.x - point2.x, point1.y - point2.y).getAngle() / P_PI * 180;
		float dis = point1.getDistance(point2);

		lineSprite->setScaleX(dis / lineSprite->getContentSize().width);
		lineSprite->setScaleY(1 / lineSprite->getContentSize().height);
		lineSprite->setPosition(realPos);
		lineSprite->setRotation(-angle);

		fireStartCurveLines.push_back(lineSprite);
	}

	// 加 随机值的 编辑框
	for (int i = 0; i < fireStartCurvePointBtnVec.size(); ++i) {
		Vec2 point = fireStartCurvePointBtnVec.at(i)->getPosition();
		// 加随机值的编辑框
		auto editBox = ExEditBox::create(Size(35, 25), ui::Scale9Sprite::create("editBg.png"));
		editBox->setAnchorPoint(Vec2(0.5, 0));
		editBox->setPosition(Vec2(point.x, curvePanelSize.height + 5));
		editBox->setInputMode(ExEditBox::InputMode::NUMERIC);
		editBox->setFontColor(Color3B::BLACK);
		editBox->setFontSize(20);
		char name[50];
		sprintf(name, "fireStartCurveRandEditBox_%d", i);
		editBox->setName(name);

		char value[20];
		sprintf(value, "%.2f", nowEditingEmitterVarietyValue->mCurveLine.points[i].z); //curvePoints.at(i).z);
		editBox->setText(value);

		editBox->setDelegate(this);
		curvePanel->addChild(editBox);

		fireStartCurveRandEditBoxVec.push_back(editBox);
	}

	// 加 连接 随机值编辑框 的线
	for (int i = 0; i < fireStartCurvePointBtnVec.size(); ++i) {
		auto lineSprite = Sprite::create("coord_xu_line.png");
		curvePanel->addChild(lineSprite);


		Vec2 point = fireStartCurvePointBtnVec.at(i)->getPosition();
		float angle = 90;
		float dis = curvePanelSize.height - point.y;

		Vec2 realPos = Vec2(point.x, point.y + dis / 2);

		lineSprite->setScaleX(dis / lineSprite->getContentSize().width);
		lineSprite->setScaleY(2 / lineSprite->getContentSize().height);
		lineSprite->setColor(Color3B(255, 80, 0));
		lineSprite->setPosition(realPos);
		lineSprite->setRotation(-angle);

		fireStartCurveRandLines.push_back(lineSprite);
	}


	this->refreshFireStartCurvePoints(fireStartCurvePointMaxHeight);
}

void ParticleUiView::deleteFireStartCurvePoints(ui::Button* btn) {
	// 删掉一个点 按钮
	auto itor = fireStartCurvePointBtnVec.begin();
	int index = 0;
	while (itor != fireStartCurvePointBtnVec.end()) {
		if ((*itor) == btn && index != 0 && index != fireStartCurvePointBtnVec.size() - 1) {
			(*itor)->removeFromParent();
			fireStartCurvePointBtnVec.erase(itor);

			// 删掉一条线
			fireStartCurveLines.at(fireStartCurveLines.size()-1)->removeFromParent();
			fireStartCurveLines.pop_back();

			// 删掉对应数据
			//nowEditingEmitterVarietyValue->curvePoints.erase(nowEditingEmitterVarietyValue->curvePoints.begin() + index);

			auto& line=nowEditingEmitterVarietyValue->mCurveLine;
            for (int j=index+1;j<line.pointNum;++j) line.points[j-1]=line.points[j];
            --line.pointNum;

			// 删掉对应 随机值 编辑框
			fireStartCurveRandEditBoxVec.at(index)->removeFromParent();
			fireStartCurveRandEditBoxVec.erase(fireStartCurveRandEditBoxVec.begin() + index);
			// 再把后面的 随机值 编辑框的名字改了
			for (int i = index; i < fireStartCurveRandEditBoxVec.size(); ++i){
				char name[50];
				sprintf(name, "fireStartCurveRandEditBox_%d", i);
				fireStartCurveRandEditBoxVec.at(i)->setName(name);
			}

			// 删掉对应 连接 随机值编辑框 的线
			fireStartCurveRandLines.at(index)->removeFromParent();
			fireStartCurveRandLines.erase(fireStartCurveRandLines.begin() + index);

			break;
		}
		index++;
		itor++;
	}
	

	this->refreshFireStartCurvePoints(fireStartCurvePointMaxHeight);
}

void ParticleUiView::refreshFireStartCurvePoints(float maxHeight) {
	auto curvePanel = seekByName(singleRootNode, "curveMap_fireStart");
	Size curvePanelSize = seekByName(singleRootNode, "curveMap_fireStart")->getContentSize();
	Vec2 curvePanelPos = Vec2(curvePanelSize.width / 2, curvePanelSize.height / 2);

	
	// 最先更新数据
	if (fireStartCurvePointBtnVec.size() == nowEditingEmitterVarietyValue->mCurveLine.pointNum) {
		for (int i = 0; i < fireStartCurvePointBtnVec.size(); ++i) {
			Vec2 pos = fireStartCurvePointBtnVec.at(i)->getPosition();
			float height = (pos.y - curvePanelSize.height / 2) / (curvePanelSize.height / 2) * fireStartCurvePointMaxHeight;
			if (fabsf(height) > maxHeight) {
				height = height / fabsf(height) * maxHeight;
			}
			//nowEditingEmitterVarietyValue->curvePoints.at(i) = Vec3(pos.x / curvePanelSize.width, height, nowEditingEmitterVarietyValue->curvePoints.at(i).z );

			auto itor = &nowEditingEmitterVarietyValue->mCurveLine.points[i];
			itor->x = pos.x / curvePanelSize.width;
			itor->y = height;
		}

	}
	//nowEditingEmitterVarietyValue->isSetCurveKB = false;
	

	// 更新 曲线 的 点按钮
	
	auto itor = fireStartCurvePointBtnVec.begin();
	int index = 0;
	while (itor != fireStartCurvePointBtnVec.end()) {
		//Vec2 inPanelPos = Vec2(nowEditingEmitterVarietyValue->curvePoints.at(index).x * curvePanelSize.width, curvePanelPos.y + (nowEditingEmitterVarietyValue->curvePoints.at(index).y / maxHeight) * curvePanelSize.height / 2);

		auto ptr = &nowEditingEmitterVarietyValue->mCurveLine.points[index];
		Vec2 inPanelPos = Vec2(ptr->x * curvePanelSize.width, curvePanelPos.y + (ptr->y / maxHeight) * curvePanelSize.height / 2);
		(*itor)->setPosition(inPanelPos);

		index++;
		itor++;
	}

	

	// 更新 连接点 的 线
	for (int i = 0; i < fireStartCurveLines.size(); ++i) {
		Vec2 point1 = fireStartCurvePointBtnVec.at(i)->getPosition();
		Vec2 point2 = fireStartCurvePointBtnVec.at(i + 1)->getPosition();
		Vec2 realPos = Vec2(point1.x + (point2.x - point1.x) / 2, point1.y + (point2.y - point1.y) / 2);

		float angle = Vec2(point1.x - point2.x, point1.y - point2.y).getAngle() / P_PI * 180;
		float dis = point1.getDistance(point2);

		fireStartCurveLines.at(i)->setScaleX(dis / fireStartCurveLines.at(i)->getContentSize().width);
		fireStartCurveLines.at(i)->setPosition(realPos);
		fireStartCurveLines.at(i)->setRotation(-angle);

	}

	// 更新 随机框 按钮
	for (int i = 0; i < fireStartCurveRandEditBoxVec.size(); ++i) {
		Vec2 point = fireStartCurvePointBtnVec.at(i)->getPosition();
		fireStartCurveRandEditBoxVec.at(i)->setPositionX(point.x);
	}

	// 更新 连接 随机框 按钮 的线
	for (int i = 0; i < fireStartCurveRandLines.size(); ++i) {
		Vec2 point = fireStartCurvePointBtnVec.at(i)->getPosition();
		float dis = curvePanelSize.height - point.y;

		fireStartCurveRandLines.at(i)->setPosition(Vec2(point.x , point.y + dis/2));
		fireStartCurveRandLines.at(i)->setScaleX(dis / fireStartCurveRandLines.at(i)->getContentSize().width);
	}

	
	fireStartCurvePointMaxHeight = maxHeight;
}

/////// ***************************** 粒子生命周期内属性的 曲线数据 相关 *****************************
void ParticleUiView::showParLifeCurvePoints() {
	isOpenParLifeCurvePanel = true;
	// 面板属性
	auto curvePanel = seekByName(singleRootNode, "curveMap_parLife");
	curvePanel->setSwallowTouches(true);
	Size curvePanelSize = curvePanel->getContentSize();
	Vec2 curvePanelPos = Vec2(curvePanelSize.width / 2, curvePanelSize.height / 2);

	// 设置 启用 复选框 是否选中，如果曲线数据大于等于2 则是启用，否则是停用
	//auto curvePoints = nowEditingEmitterVarietyValue->curvePoints;
	auto curvePoints = &nowEditingEmitterVarietyValue->mCurveLine;

	if (curvePoints->pointNum >= 2) {
		((CheckBox*)seekByName(singleRootNode, "isOpenParLifeProCheckBox"))->setSelectedState(true);
		nowEditingEmitterVarietyValue->pType = emitterPropertyType::curve;
	}
	else {
		((CheckBox*)seekByName(singleRootNode, "isOpenParLifeProCheckBox"))->setSelectedState(false);
		nowEditingEmitterVarietyValue->pType = emitterPropertyType::none;
		return;
	}

	// 找到最大高度，最左边的值，最右边的值
	parLifeCurvePointMaxHeight = 0;
	int leftPrecent = 1000;
	parLifeCurvePointLeftPrecent = 0;
	int rightPrecent = 0;
	parLifeCurvePointRightPrecent = 0;
	//auto itor = curvePoints.begin();
	//while (itor != curvePoints.end()) {
	for (int i = 0; i < curvePoints->pointNum; ++i) {
		auto itor = &curvePoints->points[i];
		if (fabsf(itor->y) > parLifeCurvePointMaxHeight) {
			parLifeCurvePointMaxHeight = itor->y * (itor->y / fabsf(itor->y));
		}
		if (itor->x < leftPrecent) {
			leftPrecent = itor->x;
		}
		if (itor->x > rightPrecent) {
			rightPrecent = itor->x;
		}
	}
	parLifeCurvePointLeftPrecent = leftPrecent;
	parLifeCurvePointRightPrecent = rightPrecent;
	
	//// 设置文字，编辑框...
	char maxHeightStr[20];
	char minHeightStr[20];
	char leftPrecentStr[20];
	char rightPrecentStr[20];
	sprintf(maxHeightStr, "%.2f", parLifeCurvePointMaxHeight);
	sprintf(minHeightStr, "-%.2f", parLifeCurvePointMaxHeight);
	sprintf(leftPrecentStr, "%.2f", parLifeCurvePointLeftPrecent);
	sprintf(rightPrecentStr, "%.2f", parLifeCurvePointRightPrecent);
	((ExEditBox*)seekByName(singleRootNode, "topYInput_parLife"))->setText(maxHeightStr);
	((Text*)seekByName(singleRootNode, "downYWord_parLife"))->setString(minHeightStr);
	((ExEditBox*)seekByName(singleRootNode, "leftXInput_parLife"))->setText(leftPrecentStr);
	((ExEditBox*)seekByName(singleRootNode, "rightXInput_parLife"))->setText(rightPrecentStr);

	// 加点
	//itor = curvePoints.begin();
	//while (itor != curvePoints.end()) {
	for (int i = 0; i < curvePoints->pointNum; ++i) {
		auto itor = &curvePoints->points[i];
		float xPos = (itor->x - parLifeCurvePointLeftPrecent) / (parLifeCurvePointRightPrecent - parLifeCurvePointLeftPrecent);
		Vec2 inPanelPos = Vec2(curvePanelPos.x - curvePanelSize.width / 2 + xPos * curvePanelSize.width, curvePanelPos.y + (itor->y / parLifeCurvePointMaxHeight) * curvePanelSize.height / 2);

		// 加一个 在曲线面板中的点 按钮
		auto curvePoint = ui::Button::create(
			"coord_point1.png",
			"coord_point2.png");

		curvePoint->setPosition(inPanelPos);
		parLifeCurvePointBtnVec.push_back(curvePoint);
		curvePoint->setSwallowTouches(false);
		curvePanel->addChild(curvePoint);
		curvePoint->addTouchEventListener(CC_CALLBACK_2(ParticleUiView::parLifeCurvePointCall, this));
	}

	// 加线 ，连接点的线 ， 
	for (int i = 0; i < parLifeCurvePointBtnVec.size() - 1; ++i) {
		auto lineSprite = Sprite::create("coord_line.png");
		curvePanel->addChild(lineSprite);

		Vec2 point1 = parLifeCurvePointBtnVec.at(i)->getPosition();
		Vec2 point2 = parLifeCurvePointBtnVec.at(i + 1)->getPosition();
		Vec2 realPos = Vec2(point1.x + (point2.x - point1.x) / 2, point1.y + (point2.y - point1.y) / 2);

		float angle = Vec2(point1.x - point2.x, point1.y - point2.y).getAngle() / P_PI * 180;
		float dis = point1.getDistance(point2);

		lineSprite->setScaleX(dis / lineSprite->getContentSize().width);
		lineSprite->setScaleY(1 / lineSprite->getContentSize().height);
		lineSprite->setPosition(realPos);
		lineSprite->setRotation(-angle);

		parLifeCurveLines.push_back(lineSprite);

	}
	// 加 随机值的 编辑框
	for (int i = 0; i < parLifeCurvePointBtnVec.size(); ++i) {
		Vec2 point = parLifeCurvePointBtnVec.at(i)->getPosition();
		// 加随机值的编辑框
		auto editBox = ExEditBox::create(Size(35, 25), ui::Scale9Sprite::create("editBg.png"));
		editBox->setAnchorPoint(Vec2(0.5, 0));
		editBox->setPosition(Vec2(point.x, curvePanelSize.height + 5));
		editBox->setInputMode(ExEditBox::InputMode::NUMERIC);
		editBox->setFontColor(Color3B::BLACK);
		editBox->setFontSize(20);
		char name[50];
		sprintf(name, "parLifeCurveRandEditBox_%d", i);
		editBox->setName(name);
		char value[20];
		sprintf(value, "%.2f", curvePoints->points[i].z); // curvePoints.at(i).z);
		editBox->setText(value);
		editBox->setDelegate(this);
		curvePanel->addChild(editBox);

		parLifeCurveRandEditBoxVec.push_back(editBox);
	}
	// 加 连接 随机值编辑框 的线
	for (int i = 0; i < parLifeCurvePointBtnVec.size(); ++i) {
		auto lineSprite = Sprite::create("coord_xu_line.png");
		curvePanel->addChild(lineSprite);


		Vec2 point = parLifeCurvePointBtnVec.at(i)->getPosition();
		float angle = 90;
		float dis = curvePanelSize.height - point.y;

		Vec2 realPos = Vec2(point.x, point.y + dis / 2);

		lineSprite->setScaleX(dis / lineSprite->getContentSize().width);
		lineSprite->setScaleY(2 / lineSprite->getContentSize().height);
		lineSprite->setColor(Color3B(255, 80, 0));
		lineSprite->setPosition(realPos);
		lineSprite->setRotation(-angle);

		parLifeCurveRandLines.push_back(lineSprite);
	}

}

void ParticleUiView::hideParLifeCurvePoints() {
	isOpenParLifeCurvePanel = false;
	// 删点按钮
	auto itor = parLifeCurvePointBtnVec.begin();
	while (itor != parLifeCurvePointBtnVec.end()) {
		(*itor)->removeFromParent();

		itor++;
	}
	parLifeCurvePointBtnVec.clear();

	// 删 连接点的线
	auto itor2 = parLifeCurveLines.begin();
	while (itor2 != parLifeCurveLines.end()) {
		(*itor2)->removeFromParent();

		itor2++;
	}
	parLifeCurveLines.clear();

	// 删随机值的编辑框
	auto itor3 = parLifeCurveRandEditBoxVec.begin();
	while (itor3 != parLifeCurveRandEditBoxVec.end()) {
		(*itor3)->removeFromParent();

		itor3++;
	}
	parLifeCurveRandEditBoxVec.clear();

	// 删连接 随机值编辑框的 线
	auto itor4 = parLifeCurveRandLines.begin();
	while (itor4 != parLifeCurveRandLines.end()) {
		(*itor4)->removeFromParent();

		itor4++;
	}
	parLifeCurveRandLines.clear();
}

void ParticleUiView::addParLifeCurvePoints(Vec2 pos) {
    if (!nowEditingEmitterVarietyValue || nowEditingEmitterVarietyValue->mCurveLine.pointNum>=MAX_CURVE_NUM) return;
	auto curvePanel = seekByName(singleRootNode, "curveMap_parLife");
	Size curvePanelSize = curvePanel->getContentSize();
	Vec2 curvePanelPos = curvePanel->convertToWorldSpace(Vec2::ZERO);


	Vec2 inPanelPos = Vec2(pos.x - curvePanelPos.x, pos.y - curvePanelPos.y);

	Vec2 value = Vec2( (inPanelPos.x / curvePanelSize.width) * (parLifeCurvePointRightPrecent - parLifeCurvePointLeftPrecent) + parLifeCurvePointLeftPrecent , (inPanelPos.y - curvePanelSize.height / 2) / (curvePanelSize.height / 2) * parLifeCurvePointMaxHeight);

	// 找到正确的位置插入
	int size = parLifeCurvePointBtnVec.size();
	for (int i = 1; i < size; ++i) {
		if (inPanelPos.x <= parLifeCurvePointBtnVec.at(i)->getPositionX()) {
			auto curvePoint = ui::Button::create(
				"coord_point1.png",
				"coord_point2.png");

			curvePoint->setPosition(inPanelPos);
			curvePoint->setSwallowTouches(false);
			curvePanel->addChild(curvePoint);
			curvePoint->addTouchEventListener(CC_CALLBACK_2(ParticleUiView::parLifeCurvePointCall, this));

			parLifeCurvePointBtnVec.insert(parLifeCurvePointBtnVec.begin() + i, curvePoint);
			//nowEditingEmitterVarietyValue->curvePoints.insert(nowEditingEmitterVarietyValue->curvePoints.begin() + i, Vec3(value.x, value.y, 0));
			
			auto& line=nowEditingEmitterVarietyValue->mCurveLine;
            for (int j=line.pointNum;j>i;--j) line.points[j]=line.points[j-1];
            ++line.pointNum;
            auto itor=&line.points[i];
			itor->x = value.x;
			itor->y = value.y;
			itor->z = 0;
			break;
		}

	}
	auto lineItor = parLifeCurveLines.begin();
	while (lineItor != parLifeCurveLines.end()) {
		(*lineItor)->removeFromParent();
		lineItor++;
	}
	parLifeCurveLines.clear();
	// 删随机值的编辑框
	auto randEditBoxItor = parLifeCurveRandEditBoxVec.begin();
	while (randEditBoxItor != parLifeCurveRandEditBoxVec.end()) {
		(*randEditBoxItor)->removeFromParent();
		randEditBoxItor++;
	}
	parLifeCurveRandEditBoxVec.clear();

	// 删连接 随机值编辑框的 线
	auto randLineItor = parLifeCurveRandLines.begin();
	while (randLineItor != parLifeCurveRandLines.end()) {
		(*randLineItor)->removeFromParent();
		randLineItor++;
	}
	parLifeCurveRandLines.clear();

	// 加线
	for (int i = 0; i < parLifeCurvePointBtnVec.size() - 1; ++i) {
		auto lineSprite = Sprite::create("coord_line.png");
		curvePanel->addChild(lineSprite);

		Vec2 point1 = parLifeCurvePointBtnVec.at(i)->getPosition();
		Vec2 point2 = parLifeCurvePointBtnVec.at(i + 1)->getPosition();
		Vec2 realPos = Vec2(point1.x + (point2.x - point1.x) / 2, point1.y + (point2.y - point1.y) / 2);

		float angle = Vec2(point1.x - point2.x, point1.y - point2.y).getAngle() / P_PI * 180;
		float dis = point1.getDistance(point2);

		lineSprite->setScaleX(dis / lineSprite->getContentSize().width);
		lineSprite->setScaleY(1 / lineSprite->getContentSize().height);
		lineSprite->setPosition(realPos);
		lineSprite->setRotation(-angle);

		parLifeCurveLines.push_back(lineSprite);
	}

	// 加 随机值的 编辑框
	for (int i = 0; i < parLifeCurvePointBtnVec.size(); ++i) {
		Vec2 point = parLifeCurvePointBtnVec.at(i)->getPosition();
		// 加随机值的编辑框
		auto editBox = ExEditBox::create(Size(35, 25), ui::Scale9Sprite::create("editBg.png"));
		editBox->setAnchorPoint(Vec2(0.5, 0));
		editBox->setPosition(Vec2(point.x, curvePanelSize.height + 5));
		editBox->setInputMode(ExEditBox::InputMode::NUMERIC);
		editBox->setFontColor(Color3B::BLACK);
		editBox->setFontSize(20);
		char name[50];
		sprintf(name, "parLifeCurveRandEditBox_%d", i);
		editBox->setName(name);

		char value[20];
		sprintf(value, "%.2f", nowEditingEmitterVarietyValue->mCurveLine.points[i].z); //nowEditingEmitterVarietyValue->curvePoints.at(i).z);
		editBox->setText(value);

		editBox->setDelegate(this);
		curvePanel->addChild(editBox);

		parLifeCurveRandEditBoxVec.push_back(editBox);
	}

	// 加 连接 随机值编辑框 的线
	for (int i = 0; i < parLifeCurvePointBtnVec.size(); ++i) {
		auto lineSprite = Sprite::create("coord_xu_line.png");
		curvePanel->addChild(lineSprite);


		Vec2 point = parLifeCurvePointBtnVec.at(i)->getPosition();
		float angle = 90;
		float dis = curvePanelSize.height - point.y;

		Vec2 realPos = Vec2(point.x, point.y + dis / 2);

		lineSprite->setScaleX(dis / lineSprite->getContentSize().width);
		lineSprite->setScaleY(2 / lineSprite->getContentSize().height);
		lineSprite->setColor(Color3B(255, 80, 0));
		lineSprite->setPosition(realPos);
		lineSprite->setRotation(-angle);

		parLifeCurveRandLines.push_back(lineSprite);
	}


	this->refreshParLifeCurvePoints(parLifeCurvePointMaxHeight);
}

void ParticleUiView::deleteParLifeCurvePoints(ui::Button* btn) {
	// 删掉一个点 按钮
	auto itor = parLifeCurvePointBtnVec.begin();
	int index = 0;
	while (itor != parLifeCurvePointBtnVec.end()) {
		if ((*itor) == btn && index != 0 && index != parLifeCurvePointBtnVec.size() - 1) {
			(*itor)->removeFromParent();
			parLifeCurvePointBtnVec.erase(itor);

			// 删掉一条线
			parLifeCurveLines.at(parLifeCurveLines.size() - 1)->removeFromParent();
			parLifeCurveLines.pop_back();

			// 删掉对应数据
			//nowEditingEmitterVarietyValue->curvePoints.erase(nowEditingEmitterVarietyValue->curvePoints.begin() + index);

			auto& line=nowEditingEmitterVarietyValue->mCurveLine;
            for (int j=index+1;j<line.pointNum;++j) line.points[j-1]=line.points[j];
            --line.pointNum;

			// 删掉对应 随机值 编辑框
			parLifeCurveRandEditBoxVec.at(index)->removeFromParent();
			parLifeCurveRandEditBoxVec.erase(parLifeCurveRandEditBoxVec.begin() + index);

			// 再把后面的 随机值 编辑框的名字改了
			for (int i = index; i < parLifeCurveRandEditBoxVec.size(); ++i){
				char name[50];
				sprintf(name, "parLifeCurveRandEditBox_%d", i);
				parLifeCurveRandEditBoxVec.at(i)->setName(name);
			}

			// 删掉对应 连接 随机值编辑框 的线
			parLifeCurveRandLines.at(index)->removeFromParent();
			parLifeCurveRandLines.erase(parLifeCurveRandLines.begin() + index);

			break;
		}
		index++;
		itor++;
	}


	this->refreshParLifeCurvePoints(parLifeCurvePointMaxHeight);
}

void ParticleUiView::refreshParLifeCurvePoints(float maxHeight) {
	auto curvePanel = seekByName(singleRootNode, "curveMap_parLife");
	Size curvePanelSize = curvePanel->getContentSize();
	Vec2 curvePanelPos = Vec2(curvePanelSize.width / 2, curvePanelSize.height / 2);

	// 先找到老的 左右两点的边界
	float oldLeftPrecent = 10000;
	float oldRightPrecent = 0;
	//auto curvePoints = nowEditingEmitterVarietyValue->curvePoints;
	auto curvePoints = &nowEditingEmitterVarietyValue->mCurveLine;
	{
		//auto itor = curvePoints.begin();
		//while (itor != curvePoints.end()) {

		for(int i = 0;i < curvePoints->pointNum; i++){
			auto itor = &curvePoints->points[i];
			if (fabsf(itor->y) > parLifeCurvePointMaxHeight) {
				parLifeCurvePointMaxHeight = itor->y * (itor->y / fabsf(itor->y));
			}
			if (itor->x < oldLeftPrecent) {
				oldLeftPrecent = itor->x;
			}
			if (itor->x > oldRightPrecent) {
				oldRightPrecent = itor->x;
			}
		}
	}

	// 最先更新数据
	if (parLifeCurvePointBtnVec.size() == nowEditingEmitterVarietyValue->mCurveLine.pointNum) {
		for (int i = 0; i < parLifeCurvePointBtnVec.size(); ++i) {
			Vec2 pos = parLifeCurvePointBtnVec.at(i)->getPosition();
			float height = (pos.y - curvePanelSize.height / 2) / (curvePanelSize.height / 2) * parLifeCurvePointMaxHeight;
			if (fabsf(height) > maxHeight) {
				height = height / fabsf(height) * maxHeight;
			}
			//float xPos = oldLeftPrecent + (pos.x / curvePanelSize.width) * (oldRightPrecent - oldLeftPrecent);
			float xPos = pos.x / curvePanelSize.width;
			xPos = parLifeCurvePointLeftPrecent + xPos * (parLifeCurvePointRightPrecent - parLifeCurvePointLeftPrecent);
			//nowEditingEmitterVarietyValue->curvePoints.at(i) = Vec3( xPos , height, nowEditingEmitterVarietyValue->curvePoints.at(i).z);
		
			auto itor = &nowEditingEmitterVarietyValue->mCurveLine.points[i];
			itor->x = xPos;
			itor->y = height;
		}

	}
	//nowEditingEmitterVarietyValue->isSetCurveKB = false;

	// 更新 曲线 的 点按钮

	auto itor = parLifeCurvePointBtnVec.begin();
	int index = 0;
	while (itor != parLifeCurvePointBtnVec.end()) {
		//float xPos = (nowEditingEmitterVarietyValue->curvePoints.at(index).x - parLifeCurvePointLeftPrecent) / (parLifeCurvePointRightPrecent - parLifeCurvePointLeftPrecent);
		//Vec2 inPanelPos = Vec2(xPos * curvePanelSize.width, curvePanelPos.y + (nowEditingEmitterVarietyValue->curvePoints.at(index).y / maxHeight) * curvePanelSize.height / 2);
		
		float xPos = (nowEditingEmitterVarietyValue->mCurveLine.points[index].x - parLifeCurvePointLeftPrecent) / (parLifeCurvePointRightPrecent - parLifeCurvePointLeftPrecent);
		auto ptr = &nowEditingEmitterVarietyValue->mCurveLine.points[index];
		Vec2 inPanelPos = Vec2(xPos * curvePanelSize.width, curvePanelPos.y + (ptr->y / maxHeight) * curvePanelSize.height / 2);
		(*itor)->setPosition(inPanelPos);

		index++;
		itor++;
	}



	// 更新 连接点 的 线
	for (int i = 0; i < parLifeCurveLines.size(); ++i) {
		Vec2 point1 = parLifeCurvePointBtnVec.at(i)->getPosition();
		Vec2 point2 = parLifeCurvePointBtnVec.at(i + 1)->getPosition();
		Vec2 realPos = Vec2(point1.x + (point2.x - point1.x) / 2, point1.y + (point2.y - point1.y) / 2);

		float angle = Vec2(point1.x - point2.x, point1.y - point2.y).getAngle() / P_PI * 180;
		float dis = point1.getDistance(point2);

		parLifeCurveLines.at(i)->setScaleX(dis / parLifeCurveLines.at(i)->getContentSize().width);
		parLifeCurveLines.at(i)->setPosition(realPos);
		parLifeCurveLines.at(i)->setRotation(-angle);

	}

	// 更新 随机框 按钮
	for (int i = 0; i < parLifeCurveRandEditBoxVec.size(); ++i) {
		Vec2 point = parLifeCurvePointBtnVec.at(i)->getPosition();
		parLifeCurveRandEditBoxVec.at(i)->setPositionX(point.x);
	}

	// 更新 连接 随机框 按钮 的线
	for (int i = 0; i < parLifeCurveRandLines.size(); ++i) {
		Vec2 point = parLifeCurvePointBtnVec.at(i)->getPosition();
		float dis = curvePanelSize.height - point.y;

		parLifeCurveRandLines.at(i)->setPosition(Vec2(point.x, point.y + dis / 2));
		parLifeCurveRandLines.at(i)->setScaleX(dis / parLifeCurveRandLines.at(i)->getContentSize().width);
	}


	parLifeCurvePointMaxHeight = maxHeight;
}

//////***************************** 发射时粒子 “颜色” 属性的 曲线数据 相关 *****************************
void ParticleUiView::showFireStartCurveColors() {
	isOpenFireStartCurveColorPanel = true;

	auto colorLine = seekByName(singleRootNode, "curveColorValueShowLine");
	Size colorLineSize = colorLine->getContentSize();

	char durationStr[20];
	sprintf(durationStr,"%.2f",nowEditingSignalPar->_duration);
	((Text*)seekByName(singleRootNode, "curveColorValue_rightDuration"))->setString(durationStr);

	auto curveColors = nowEditingEmitterColorValue->curveColors;

	// 创建 颜色 按钮
	auto itor = curveColors.begin();
	while (itor != curveColors.end()) {

		Vec2 inPanelPos = Vec2( (*itor).x * colorLineSize.width , colorLineSize.height + 5); 

		auto curvePoint = ui::Button::create(
			"curveColorPointer.png",
			"curveColorPointer.png");
		curvePoint->setAnchorPoint(Vec2(0.5,0));
		curvePoint->setPosition(inPanelPos);
		fireStartCurveColorBtnVec.push_back(curvePoint);
		curvePoint->setSwallowTouches(false);
		fireStartCurveColorLine->addChild(curvePoint);

		curvePoint->setColor((*itor).colorY);

		curvePoint->addTouchEventListener(CC_CALLBACK_2(ParticleUiView::fireStartCurveColorCall, this));

		itor++;
	}

	this->refreshFireStartCurveColors();
}
void ParticleUiView::hideFireStartCurveColors() {
	isOpenFireStartCurveColorPanel = false;
	// 删点按钮
	auto itor = fireStartCurveColorBtnVec.begin();
	while (itor != fireStartCurveColorBtnVec.end()) {
		(*itor)->removeFromParent();
		itor++;
	}
	fireStartCurveColorBtnVec.clear();
}
void ParticleUiView::addFireStartCurveColors(float posX) {
    if (!nowEditingEmitterColorValue || nowEditingEmitterColorValue->curveColors.size()>=MAX_CURVE_NUM) return;
	auto colorLine = seekByName(singleRootNode, "curveColorValueShowLine");
	Size colorLineSize = colorLine->getContentSize();
	Vec2 colorLinePos = colorLine->convertToWorldSpace(Vec2::ZERO);


	Vec2 inPanelPos = Vec2( (posX - colorLinePos.x) , colorLineSize.height + 5);

	auto curvePoint = ui::Button::create(
		"curveColorPointer.png",
		"curveColorPointer.png");
	curvePoint->setAnchorPoint(Vec2(0.5, 0));
	curvePoint->setPosition(inPanelPos);
	fireStartCurveColorBtnVec.push_back(curvePoint);
	curvePoint->setSwallowTouches(false);
	fireStartCurveColorLine->addChild(curvePoint);
	curvePoint->addTouchEventListener(CC_CALLBACK_2(ParticleUiView::fireStartCurveColorCall, this));

	colorCurvePoint colorPoint;
	colorPoint.x = inPanelPos.x / colorLineSize.width;
	colorPoint.colorY = Color3B(255, 255, 255);
	nowEditingEmitterColorValue->curveColors.push_back(colorPoint);

	this->refreshFireStartCurveColors();
}
void ParticleUiView::deleteFireStartCurveColors(ui::Button* btn) {
	if (fireStartCurveColorBtnVec.size() <= 1) {
		return;
	}

	if ((Widget*)btn == nowEditingColorNode) {
		this->hideSetColorPanel();
	}

	auto itor = fireStartCurveColorBtnVec.begin();
	int index = 0;
	while (itor != fireStartCurveColorBtnVec.end()) {
		if ((*itor) == btn) {
			(*itor)->removeFromParent();
			fireStartCurveColorBtnVec.erase(itor);

			// 删掉对应数据
			nowEditingEmitterColorValue->curveColors.erase(nowEditingEmitterColorValue->curveColors.begin() + index);

			break;
		}
		index++;
		itor++;
	}

	this->refreshFireStartCurveColors();
}
void ParticleUiView::refreshFireStartCurveColors() {
	CCASSERT(fireStartCurveColorLine, "refreshFireStartCurveColors must have fireStartCurveColorLine !!");
	CCASSERT(nowEditingEmitterColorValue->curveColors.size() < 28, "refreshFireStartCurveColors :nowEditingEmitterColorValue num too many !!");
	auto colorLine = seekByName(singleRootNode, "curveColorValueShowLine");
	Vec2 colorLinePos = colorLine->convertToWorldSpace(Vec2::ZERO);
	Size colorLineSize = colorLine->getContentSize();

	// 排一波序
	int btnSize = fireStartCurveColorBtnVec.size();
	for (int i = 0; i < btnSize - 1; ++i){
		for (int j = i; j < btnSize; ++j){
			if (fireStartCurveColorBtnVec.at(i)->getPositionX() > fireStartCurveColorBtnVec.at(j)->getPositionX()){
				std::swap(fireStartCurveColorBtnVec.at(i), fireStartCurveColorBtnVec.at(j));
			}
		}
	}

	// 先更新一波数据
	if (fireStartCurveColorBtnVec.size() == nowEditingEmitterColorValue->curveColors.size()){
		auto itor = fireStartCurveColorBtnVec.begin();
		int index = 0;
		while (itor != fireStartCurveColorBtnVec.end()) {
			nowEditingEmitterColorValue->curveColors.at(index).x = (*itor)->getPositionX() / colorLineSize.width;
			nowEditingEmitterColorValue->curveColors.at(index).colorY = (*itor)->getColor();

			index++;
			itor++;
		}
	}
	
	const int maxNum = 30; 
	static float pos[maxNum];
	static float colorR[maxNum];
	static float colorG[maxNum];
	static float colorB[maxNum];

	int index = 0;
	if (nowEditingEmitterColorValue->curveColors.size() > 0){
		
		int size = nowEditingEmitterColorValue->curveColors.size();

		pos[index] = 0;
		colorR[index] = nowEditingEmitterColorValue->curveColors.at(0).colorY.r;
		colorG[index] = nowEditingEmitterColorValue->curveColors.at(0).colorY.g;
		colorB[index] = nowEditingEmitterColorValue->curveColors.at(0).colorY.b;
		index++;

		auto itor = nowEditingEmitterColorValue->curveColors.begin();
		while (itor != nowEditingEmitterColorValue->curveColors.end()) {
			pos[index] = (*itor).x;
			colorR[index] = (*itor).colorY.r;
			colorG[index] = (*itor).colorY.g;
			colorB[index] = (*itor).colorY.b;

			index++;
			itor++;
		}

		
		pos[index] = 1;
		colorR[index] = nowEditingEmitterColorValue->curveColors.at(size-1).colorY.r;
		colorG[index] = nowEditingEmitterColorValue->curveColors.at(size-1).colorY.g;
		colorB[index] = nowEditingEmitterColorValue->curveColors.at(size-1).colorY.b;
		index++;
	}

	



	if (index >= 1) {
		fireStartCurveColorLine->setIntArg("colorNum", index);
		fireStartCurveColorLine->setFloatVecArg("pos", pos, index);  
		fireStartCurveColorLine->setFloatVecArg("colorR", colorR, index);
		fireStartCurveColorLine->setFloatVecArg("colorG", colorG, index);
		fireStartCurveColorLine->setFloatVecArg("colorB", colorB, index);
		
		
	}
}

//////***************************** 粒子生命周期内 “颜色” 属性的 曲线数据 相关 *****************************
void ParticleUiView::showParLifeCurveColors() {
	isOpenParLifeCurveColorPanel = true;
	// 打开面板
	auto panel = seekByName(singleRootNode, "parLifeProColorValuePanel"); 
	panel->setVisible(true);
	
	// 复选框 是否启用
	auto curveColors = nowEditingEmitterColorValue->curveColors;
	if (curveColors.size() >= 2) {
		((CheckBox*)seekByName(singleRootNode, "isOpenParLifeProColorCheckBox"))->setSelectedState(true);
		nowEditingEmitterColorValue->pType = emitterPropertyType::curve;
	}
	else {
		((CheckBox*)seekByName(singleRootNode, "isOpenParLifeProColorCheckBox"))->setSelectedState(false);
		nowEditingEmitterColorValue->pType = emitterPropertyType::none;
		return;
	}

	// 创建颜色条 shader
	auto colorLine = seekByName(singleRootNode, "parLifeProColorValueShowLine");
	Size colorLineSize = colorLine->getContentSize();
	if (!parLifeCurveColorLine) {
		parLifeCurveColorLine = ShaderSprite::create("curveColorLineShader.png");
		parLifeCurveColorLine->setShaderFile("curveColorLine.vsh", "curveColorLine.fsh");
		parLifeCurveColorLine->setPosition(Vec2(colorLineSize.width*0.5, colorLineSize.height*0.5));

		colorLine->addChild(parLifeCurveColorLine);
	}

	// 设置左右两边的precent
	parLifeCurveColorLeftPrecent = curveColors.at(0).x;
	parLifeCurveColorRightPrecent = curveColors.at(curveColors.size() - 1).x;

	char leftPrecentStr[20];
	sprintf(leftPrecentStr, "%.2f", parLifeCurveColorLeftPrecent);
	((ExEditBox*)seekByName(singleRootNode, "parLifeProColor_leftSideInput"))->setText(leftPrecentStr);

	char rightPrecentStr[20];
	sprintf(rightPrecentStr, "%.2f", parLifeCurveColorRightPrecent);
	((ExEditBox*)seekByName(singleRootNode, "parLifeProColor_rightSideInput"))->setText(rightPrecentStr);

	
	// 创建 颜色 按钮
	auto itor = curveColors.begin();
	while (itor != curveColors.end()) {
		float posX = ((*itor).x - parLifeCurveColorLeftPrecent) / (parLifeCurveColorRightPrecent - parLifeCurveColorLeftPrecent) * colorLineSize.width;
		Vec2 inPanelPos = Vec2(posX, colorLineSize.height + 5);

		auto curvePoint = ui::Button::create(
			"curveColorPointer.png",
			"curveColorPointer.png");
		curvePoint->setAnchorPoint(Vec2(0.5, 0));
		curvePoint->setPosition(inPanelPos);
		parLifeCurveColorBtnVec.push_back(curvePoint);
		curvePoint->setSwallowTouches(false);
		parLifeCurveColorLine->addChild(curvePoint);

		curvePoint->setColor((*itor).colorY);

		curvePoint->addTouchEventListener(CC_CALLBACK_2(ParticleUiView::parLifeCurveColorCall, this));

		itor++;
	}

	this->refreshParLifeCurveColors();
}

void ParticleUiView::hideParLifeCurveColors() {
	// 关闭面板
	auto panel = seekByName(singleRootNode, "parLifeProColorValuePanel");
	panel->setVisible(false);

	isOpenParLifeCurveColorPanel = false;

	this->hideSetColorPanel();

	// 删点按钮
	auto itor = parLifeCurveColorBtnVec.begin();
	while (itor != parLifeCurveColorBtnVec.end()) {
		(*itor)->removeFromParent();
		itor++;
	}
	parLifeCurveColorBtnVec.clear();

	if (parLifeCurveColorLine) {
		if (parLifeCurveColorLine->getParent()) {
			parLifeCurveColorLine->removeFromParent();
		}
		parLifeCurveColorLine = nullptr;
	}

}
void ParticleUiView::addParLifeCurveColors(float posX) {
    if (!nowEditingEmitterColorValue || nowEditingEmitterColorValue->curveColors.size()>=MAX_CURVE_NUM) return;
	auto colorLine = seekByName(singleRootNode, "parLifeProColorValueShowLine");
	Size colorLineSize = colorLine->getContentSize();
	Vec2 colorLinePos = colorLine->convertToWorldSpace(Vec2::ZERO);

	Vec2 inPanelPos = Vec2((posX - colorLinePos.x), colorLineSize.height + 5);

	int index = 0;
	auto itor = parLifeCurveColorBtnVec.begin();
	while (itor != parLifeCurveColorBtnVec.end()) {
		if (inPanelPos.x < (*itor)->getPositionX()) {
			break;
		}
		index++;
		itor++;
	}
	auto curvePoint = ui::Button::create(
		"curveColorPointer.png",
		"curveColorPointer.png");
	curvePoint->setAnchorPoint(Vec2(0.5, 0));
	curvePoint->setPosition(inPanelPos);
	parLifeCurveColorBtnVec.insert(parLifeCurveColorBtnVec.begin() + index , curvePoint);
	curvePoint->setSwallowTouches(false);
	parLifeCurveColorLine->addChild(curvePoint);
	curvePoint->addTouchEventListener(CC_CALLBACK_2(ParticleUiView::parLifeCurveColorCall, this));

	colorCurvePoint colorPoint;
	colorPoint.x = parLifeCurveColorLeftPrecent + inPanelPos.x / colorLineSize.width * (parLifeCurveColorRightPrecent - parLifeCurveColorLeftPrecent);
	colorPoint.colorY = Color3B(255, 255, 255);
	nowEditingEmitterColorValue->curveColors.insert(nowEditingEmitterColorValue->curveColors.begin() + index , colorPoint);

	this->refreshParLifeCurveColors();
}
void ParticleUiView::deleteParLifeCurveColors(ui::Button* btn) {
	if (parLifeCurveColorBtnVec.size() <= 2) {
		return;
	}

	// 不能删除左右两个点
	if (btn == parLifeCurveColorBtnVec.at(0) || btn == parLifeCurveColorBtnVec.at(parLifeCurveColorBtnVec.size() - 1)) {
		return;
	}

	if ((Widget*)btn == nowEditingColorNode) {
		this->hideSetColorPanel();
	}


	auto itor = parLifeCurveColorBtnVec.begin();
	int index = 0;
	while (itor != parLifeCurveColorBtnVec.end()) {
		if ((*itor) == btn) {
			(*itor)->removeFromParent();
			parLifeCurveColorBtnVec.erase(itor);

			// 删掉对应数据
			nowEditingEmitterColorValue->curveColors.erase(nowEditingEmitterColorValue->curveColors.begin() + index);

			break;
		}
		index++;
		itor++;
	}

	this->refreshParLifeCurveColors();
}
void ParticleUiView::refreshParLifeCurveColors() {
	CCASSERT(parLifeCurveColorLine, "refreshParLifeCurveColors must have parLifeCurveColorLine !!");
	CCASSERT(nowEditingEmitterColorValue->curveColors.size() < 28, "refreshParLifeCurveColors :nowEditingEmitterColorValue num too many !!");
	auto colorLine = seekByName(singleRootNode, "parLifeProColorValueShowLine");
	Vec2 colorLinePos = colorLine->convertToWorldSpace(Vec2::ZERO);
	Size colorLineSize = colorLine->getContentSize();

	// 排一波序
	int btnSize = parLifeCurveColorBtnVec.size();
	for (int i = 0; i < btnSize - 1; ++i) {
		for (int j = i; j < btnSize; ++j) {
			if (parLifeCurveColorBtnVec.at(i)->getPositionX() > parLifeCurveColorBtnVec.at(j)->getPositionX()) {
				std::swap(parLifeCurveColorBtnVec.at(i), parLifeCurveColorBtnVec.at(j));
			}
		}
	}

	// 先更新一波数据
	if (parLifeCurveColorBtnVec.size() == nowEditingEmitterColorValue->curveColors.size()) {
		auto itor = parLifeCurveColorBtnVec.begin();
		int index = 0;
		while (itor != parLifeCurveColorBtnVec.end()) {
			nowEditingEmitterColorValue->curveColors.at(index).x = parLifeCurveColorLeftPrecent + (*itor)->getPositionX() / colorLineSize.width * (parLifeCurveColorRightPrecent - parLifeCurveColorLeftPrecent);
			nowEditingEmitterColorValue->curveColors.at(index).colorY = (*itor)->getColor();

			index++;
			itor++;
		}
	}

	const int maxNum = 30;
	static float pos[maxNum];
	static float colorR[maxNum];
	static float colorG[maxNum];
	static float colorB[maxNum];

	int index = 0;
	if (nowEditingEmitterColorValue->curveColors.size() > 0) {

		int size = nowEditingEmitterColorValue->curveColors.size();

		auto itor = nowEditingEmitterColorValue->curveColors.begin();
		while (itor != nowEditingEmitterColorValue->curveColors.end()) {
			pos[index] = ((*itor).x - parLifeCurveColorLeftPrecent) / (parLifeCurveColorRightPrecent - parLifeCurveColorLeftPrecent);
			colorR[index] = (*itor).colorY.r;
			colorG[index] = (*itor).colorY.g;
			colorB[index] = (*itor).colorY.b;

			index++;
			itor++;
		}

	}

	if (index >= 1) {
		parLifeCurveColorLine->setIntArg("colorNum", index);
		parLifeCurveColorLine->setFloatVecArg("pos", pos, index);
		parLifeCurveColorLine->setFloatVecArg("colorR", colorR, index);
		parLifeCurveColorLine->setFloatVecArg("colorG", colorG, index);
		parLifeCurveColorLine->setFloatVecArg("colorB", colorB, index);

	}
}


///////////////////******* 打开 粒子生命周期内的属性面板
